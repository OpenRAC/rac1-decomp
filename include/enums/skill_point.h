#ifndef ENUMS_SKILL_POINT_H
#define ENUMS_SKILL_POINT_H

/* Entries of gSkillPoints, in the order of the list in the pause menu. The level that gives each one, and what it is
   for, are from the code that sets it. */
enum SkillPoint {
    SKILL_POINT_NOVALIS_FIGHTER = 0, /* a fighter or a bomber shot down */
    SKILL_POINT_ARIDIA_SWINGSHOT = 1, /* the last six Swingshot targets of the factory without touching the ground */
    SKILL_POINT_ARIDIA_SHIPS = 2, /* three transports shot down */
    SKILL_POINT_KERWAN_STATUE = 3, /* stood between the legs of the statue */
    SKILL_POINT_KERWAN_BLIMP = 4,
    SKILL_POINT_KERWAN_QWARK_BOT = 5, /* its statue destroyed */
    SKILL_POINT_EUDORA_VEHICLES = 6, /* ten hit */
    SKILL_POINT_ALL_TRICKS = 7, /* the hardest trick in the race of Rilgar */
    SKILL_POINT_CHICKEN_TANK = 8, /* an Extermitank of Rilgar turned into a chicken */
    SKILL_POINT_FAST_RACE = 9, /* the race of Rilgar in at most 96 seconds, 95 at 60 Hz */
    SKILL_POINT_QUEEN_WITH_WRENCH = 10, /* the Alien Queen of Blarg beaten with the wrench only */
    SKILL_POINT_BATALIA_GRIND = 11, /* the grind rail without hitting anything */
    SKILL_POINT_BATALIA_FIGHTER = 12, /* one shot down while the hero rides the turret */
    SKILL_POINT_BATALIA_TANKS = 13, /* tanks 1 and 2 of the four, by the Sand Mouse */
    SKILL_POINT_GASPAR_AIRSHIPS = 14, /* all ten destroyed */
    SKILL_POINT_GASPAR_SHIPS = 15, /* five shot down with the turret */
    SKILL_POINT_ORXON_SCREAMER = 16, /* one shot through the hole for the sniper */
    SKILL_POINT_ORXON_FORCE_FIELD = 17, /* an enemy lured into one */
    SKILL_POINT_BLARG_SHIPS = 18, /* three saucers of Pokitaru shot down with the Visibomb */
    SKILL_POINT_POKITARU_CRATES = 19, /* all crates in the sea */
    SKILL_POINT_HOVEN_ANKLEBITERS = 20, /* all of one group */
    SKILL_POINT_HOVEN_HELICOPTERS = 21, /* five, without the turret */
    SKILL_POINT_GEMLIK_CARGO_SHIPS = 22, /* all of them */
    SKILL_POINT_OLTANIS_STREET_LIGHTS = 23, /* all of them */
    SKILL_POINT_OLTANIS_FIGHTERS = 24, /* three */
    SKILL_POINT_KALEBO_GRIND = 25, /* the long grind rail without hitting anything */
    SKILL_POINT_KALEBO_TRICKS = 26, /* 4500 points in the hoverboard race */
    SKILL_POINT_FLEET_HOLOGUISE = 27, /* all enemies where the Hologuise is needed */
    SKILL_POINT_FLEET_WATER = 28, /* through the water unhurt */
    SKILL_POINT_VELDIN_COMMANDOS = 29, /* ten elite commandos of Veldin with the wrench */
    SKILL_POINT_COUNT = 30
};

#endif /* ENUMS_SKILL_POINT_H */
