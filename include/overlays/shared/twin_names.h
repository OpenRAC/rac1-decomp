#ifndef OVERLAYS_SHARED_TWIN_NAMES_H
#define OVERLAYS_SHARED_TWIN_NAMES_H

/* A level has many small functions that have the same instructions and differ only in the function that they call. The
   project counts them as one function and gives them one symbol. These names say what the one does that the game calls
   at a place; the byte check cannot tell them apart. The file that uses a name declares the symbol, with the arguments
   that it needs. */

/* A twin of call_through_wrapper (weapon_hud_and_counters.h has more). */
#define prepare_strip_drawing call_through_wrapper /* queue_strip_vu_state: gets the vector unit ready to draw */

/* An empty function next to the code that calls it, so not Profile_Mark, which is empty too. */
#define empty_function Profile_Mark

#endif /* OVERLAYS_SHARED_TWIN_NAMES_H */
