#ifndef OVERLAYS_SHARED_CUTSCENE_AND_MOVIE_PLAYBACK_H
#define OVERLAYS_SHARED_CUTSCENE_AND_MOVIE_PLAYBACK_H

/* Functions defined in src/overlays/shared/cutscene_and_movie_playback.c. */

#include "common.h"

extern void PlayMovieEntryIfIdle(int);
/* The levels 2, 8 and 16 have a twin of it for three other movies, which are not of the story: extra_movies of
   DiscTable. They differ only in that offset, so the project gives them one symbol. This name says where the game calls
   the twin; the byte check cannot tell them apart. */
#define play_extra_movie PlayMovieEntryIfIdle
extern void start_scene(int);
extern void update_play_frame(void);
extern void play_queued_movie(void);
extern void queue_language_zero_movie(int);
extern void queue_movie_with_game_language(int);
extern void reset_frame_counters(void);
extern void start_slideshow(void);
extern void update_cutscene_playback(void);
extern void update_game_frame_and_idle_counters(void);
extern void update_slideshow(void);

#endif /* OVERLAYS_SHARED_CUTSCENE_AND_MOVIE_PLAYBACK_H */
