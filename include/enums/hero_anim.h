#ifndef ENUMS_HERO_ANIM_H
#define ENUMS_HERO_ANIM_H

/* Animations of Ratchet's class (the sequence that set_hero_animation starts). Our names. ARMED: with a rocket in hand. */
enum HeroAnim {
    HERO_ANIM_BOARD_RIDE = 82,
    HERO_ANIM_BOARD_AIR = 85,
    HERO_ANIM_BOARD_CRASH = 97,
    HERO_ANIM_BOARD_WALL_HIT = 98,
    HERO_ANIM_BOARD_BOOST = 104,
    HERO_ANIM_BOARD_TRICK_1 = 105, /* L1 */
    HERO_ANIM_BOARD_TRICK_2 = 106, /* R1 */
    HERO_ANIM_BOARD_TRICK_3 = 107, /* L2 */
    HERO_ANIM_BOARD_TRICK_4 = 108, /* R2 */
    HERO_ANIM_BOARD_RIDE_ARMED = 125,
    HERO_ANIM_BOARD_BOOST_ARMED = 126,
    HERO_ANIM_BOARD_AIR_ARMED = 127
};

#endif /* ENUMS_HERO_ANIM_H */
