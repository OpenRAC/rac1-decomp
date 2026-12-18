#ifndef ITEM_ID_H
#define ITEM_ID_H

/*
 * Ids of the items: the index into item_available, weapon_ammo_counts and item_defs, and HeroItemSlot.item_id.
 *
 * The names come from the game's own pickup messages (item_pickup_banner_ids, "You got the Sonic Summoner!") and from
 * the
 * moby class in item_defs. 0 is no item, and -1 is what hero_slot_item_id returns for an empty slot.
 */
enum ItemId {
    ITEM_NONE = 0,
    /* On Clank's back (hero slot 3). */
    ITEM_PLAIN_PACK = 1, /* no message; spawned as the second moby of the slot */
    ITEM_HELI_PACK = 2,
    ITEM_THRUSTER_PACK = 3,
    ITEM_HYDRO_PACK = 4,
    /* On the head (slot 2). */
    ITEM_SONIC_SUMMONER = 5,
    ITEM_O2_MASK = 6,
    ITEM_PILOTS_HELMET = 7,
    /* In the hand (slot 0). */
    ITEM_WRENCH = 8,
    ITEM_SUCK_CANNON = 9,
    ITEM_BOMB_GLOVE = 10,
    ITEM_DEVASTATOR = 11,
    ITEM_SWINGSHOT = 12,
    ITEM_VISIBOMB = 13,
    ITEM_TAUNTER = 14,
    ITEM_BLASTER = 15,
    ITEM_PYROCITOR = 16,
    ITEM_MINE_GLOVE = 17,
    ITEM_WALLOPER = 18,
    ITEM_TESLA_CLAW = 19,
    ITEM_GLOVE_OF_DOOM = 20,
    ITEM_MORPH_O_RAY = 21,
    ITEM_HYDRODISPLACER = 22,
    ITEM_RYNO = 23,
    ITEM_DRONE_DEVICE = 24,
    ITEM_DECOY_GLOVE = 25,
    ITEM_TRESPASSER = 26,
    ITEM_METAL_DETECTOR = 27,
    /* On the feet (slot 1). */
    ITEM_MAGNEBOOTS = 28,
    ITEM_GRINDBOOTS = 29,
    ITEM_HOVERBOARD = 30,
    /* In the hand again. */
    ITEM_HOLOGUISE = 31,
    ITEM_PDA = 32,
    /* Always on (slots 4 and 5). */
    ITEM_MAP_O_MATIC = 33,
    ITEM_BOLT_GRABBER = 34,
    ITEM_PERSUADER = 35,
    /* A second record with the Devastator's moby, held only in control mode 22: in any other, the hero goes back to the
       wrench. */
    ITEM_DEVASTATOR_36 = 36,
    /* Not an item: in Hero.pending_item and Hero.saved_item it stands for "nothing in this slot". */
    ITEM_TAKE_OFF = 38
};

#endif /* ITEM_ID_H */
