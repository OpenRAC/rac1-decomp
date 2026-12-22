#ifndef OVERLAYS_SHARED_TEXTURED_GRID_H
#define OVERLAYS_SHARED_TEXTURED_GRID_H

#include "game/audio/music.h"

/* Calls draw_textured_grid with the grid of the level. It differs from register_audio_stream_callback of the main
   program only in addresses, so the project gives it that symbol. */
#define draw_grid_of_level register_audio_stream_callback

#endif /* OVERLAYS_SHARED_TEXTURED_GRID_H */
