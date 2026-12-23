#ifndef OVERLAYS_SHARED_SOUND_PLAYBACK_H
#define OVERLAYS_SHARED_SOUND_PLAYBACK_H

/* Functions defined in src/overlays/shared/sound_playback.c. */

#include "common.h"

extern int voice_is_playing(void *, int);
extern int Sound_PlayClassSound(int, int, void *, int);
extern int Sound_SetPitchBend(int, int);
/* On many levels a twin comes before it, which sets VoicePoolRow.volume. They differ only in that offset, so the
   project counts them as one function and gives them one symbol. This name says where the game calls the twin; the byte
   check cannot tell them apart. */
#define Sound_SetVolume Sound_SetPitchBend
extern void Sound_StopSlot(int);
extern int play_voice(int a, int b, int c, int d);
extern int play_footstep(int, int, int, int, int);
extern void set_sound_box_update(void *);
extern void update_hero_ship(void);

#endif /* OVERLAYS_SHARED_SOUND_PLAYBACK_H */
