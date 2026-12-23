#ifndef GAME_AUDIO_SOUND_H
#define GAME_AUDIO_SOUND_H

/* Functions defined in src/game/audio/sound.c. */

#include "common.h"

extern int Moby_PlaySound(int, int, void *);
extern int Moby_PlayCommonSound(int, int, int);
extern int Moby_PlayLevelSound(int, int, void *);
extern int calculate_voice_distance_volume(void *, float, float, float);
extern void run_sound_updaters(void);
extern void initialize_gameplay_sound_system(void);
extern int load_audio_bank_by_location(int);
extern void release_voice_slot(int);
extern void sound_StopAllSounds(void);

#endif /* GAME_AUDIO_SOUND_H */
