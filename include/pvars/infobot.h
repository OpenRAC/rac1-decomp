#ifndef PVARS_INFOBOT_H
#define PVARS_INFOBOT_H

/* Moby.state of an Infobot */
enum InfobotState {
    INFOBOT_STARTS = 0,
    INFOBOT_HIDDEN = 1, /* until code of the level sets another state */
    INFOBOT_WAITS = 2, /* for the hero */
    INFOBOT_WAITS_AT_STOP = 3, /* it flies on when the hero comes near */
    INFOBOT_FLIES_TO_STOP = 4,
    INFOBOT_CIRCLES_ON_TRAIN = 5,
    INFOBOT_LEAVES_TRAIN = 6, /* along `path` */
    INFOBOT_CIRCLES = 7, /* over the end of `path` */
    INFOBOT_TAKEN = 8,
    INFOBOT_SCENE = 9, /* the first scene plays */
    INFOBOT_MOVIE = 10, /* what the Infobot shows */
    INFOBOT_LAST_SCENE = 11
};

#endif /* PVARS_INFOBOT_H */
