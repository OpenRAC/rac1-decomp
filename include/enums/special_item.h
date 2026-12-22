#ifndef ENUMS_SPECIAL_ITEM_H
#define ENUMS_SPECIAL_ITEM_H

/* Rows of gSpecialItems: a few items, and what was done or seen in the levels. They are kept in a save. Those of
   Pokitaru are in enum PokitaruProgress, those of Kerwan, Batalia, Gemlik and Quartu in the files that use them. The
   others stay numbers until it is clear what they are. */
enum SpecialItem {
    SPECIAL_ITEM_ZOOMERATOR = 0, /* prize of the race on Rilgar, which is won only while the hero does not have it */
    SPECIAL_ITEM_RARITANIUM = 1, /* from an NPC on Hoven */
    SPECIAL_ITEM_CODEBOT = 2,
    SPECIAL_ITEM_PREMIUM_NANOTECH = 4, /* the hero has 5 health */
    SPECIAL_ITEM_ULTRA_NANOTECH = 5, /* 8 health */
    SPECIAL_ITEM_MET_CLANK_ON_VELDIN = 8,
    SPECIAL_ITEM_NOVALIS_CRANK_DONE = 12, /* two bolt cranks (52 and 53 in the save) */
    SPECIAL_ITEM_NOVALIS_CAVE_OPEN = 14, /* the wall in front of it is broken */
    SPECIAL_ITEM_SAVE_ICON_SHOWN = 16, /* the hint about the icon of the automatic save */
    SPECIAL_ITEM_ARIDIA_ROCKS_GONE = 21,
    SPECIAL_ITEM_EUDORA_LOCK_OPEN = 28, /* two locks for the Trespasser */
    SPECIAL_ITEM_EUDORA_CRANK_DONE = 30, /* two bolt cranks */
    SPECIAL_ITEM_BLARG_LIFT_REACHED = 32,
    SPECIAL_ITEM_BLARG_WARSHIP_REACHED = 33,
    SPECIAL_ITEM_BLARG_BUTTON_OPEN = 34,
    SPECIAL_ITEM_BLARG_QUEEN_DEAD = 35,
    SPECIAL_ITEM_BLARG_INFOBOT_AT_DOCK = 36,
    SPECIAL_ITEM_BLARG_TRESPASSER_USED = 37,
    SPECIAL_ITEM_UMBRIS_SAW_ARRIVAL = 40, /* scenes */
    SPECIAL_ITEM_UMBRIS_SAW_BOSS = 41,
    SPECIAL_ITEM_UMBRIS_SAW_INFOBOT = 42,
    SPECIAL_ITEM_GASPAR_ANY_AIRSHIP_DOWN = 56,
    SPECIAL_ITEM_GASPAR_AIRSHIP_DOWN = 57, /* and the number of the airship, 0 to 9 */
    SPECIAL_ITEM_GASPAR_BARRIER_BROKEN = 67, /* and the number of the barrier, 0 to 2 */
    SPECIAL_ITEM_ORXON_SAW_MAGNEBOOTS =
        72, /* what plays when Clank is back at the ship: scenes and the infobot's movie */
    SPECIAL_ITEM_ORXON_SAW_POKITARU_1 = 73,
    SPECIAL_ITEM_ORXON_SAW_INFOBOT = 74,
    SPECIAL_ITEM_ORXON_SAW_POKITARU_2 = 75,
    SPECIAL_ITEM_ORXON_DOOR_OPENED = 76, /* and the number of the door, 1 to 3 */
    SPECIAL_ITEM_ORXON_GATE_OPEN = 80, /* between the two parts of the level; the map shows the way through */
    SPECIAL_ITEM_GOT_RARITANIUM = 97, /* the miner on Hoven gave it; it stays when it is traded for the Persuader */
    SPECIAL_ITEM_OLTANIS_SAW_ARRIVAL = 104, /* scene */
    SPECIAL_ITEM_KALEBO3_ROOM_BEATEN = 114, /* and the number of the room, 0 to 3: all test dummies there */
    SPECIAL_ITEM_FLEET_CODEBOT_FOUND = 120, /* with SPECIAL_ITEM_CODEBOT; it is what ends a mission of Fleet */
    SPECIAL_ITEM_VELDIN2_WATER_MOVED = 126, /* the pools that started empty are full, and the other way round */
    SPECIAL_ITEM_VELDIN2_RED_LOCK_DOWN = 127
};

#endif /* ENUMS_SPECIAL_ITEM_H */
