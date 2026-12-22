#ifndef PVARS_TRAIN_H
#define PVARS_TRAIN_H

/* Moby.command of the engine of the train of Kerwan. The Infobot reads it too (crates_and_veldin_ship.c) */
enum TrainCommand {
    TRAIN_SETS_UP = 0,
    TRAIN_GETS_READY = 1,
    TRAIN_GOES_TO_STATION = 2,
    TRAIN_WAITS = 3,
    TRAIN_RIDES = 4, /* round its path, until all is done on it */
    TRAIN_ARRIVES = 5,
    TRAIN_HAS_ARRIVED = 6,
    TRAIN_STANDS = 7 /* nothing found sets it */
};

#endif /* PVARS_TRAIN_H */
