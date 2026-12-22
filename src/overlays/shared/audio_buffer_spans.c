/* A copy of audioDecBeginPut (src/game/movie/audiodec.c) in the level programs. The level's copy of pcmCallback calls
   it, for the movies that a level plays. Starts at 0x002EFC90 (was movie_audiodec_002EFC90.c). */
#include "common.h"
#include "include_asm.h"
#include "structs/movie.h"

/* Gives the two places where new bytes of sound can go: first the header and then the ring, or the two free parts
   of the ring. The second one has size 0 when it is not needed. */
void SplitAudioBufferSpans(AudioDec *audio, unsigned char **first, int *first_size, unsigned char **second,
                           int *second_size) {
    if (audio->state == AUDIO_WAITS_FOR_HEADER) {
        if (audio->mode != AUDIO_HAS_NO_HEADER) {
            *first = (unsigned char *)audio + (audio->header_bytes + (int)&((AudioDec *)0)->header);
            *first_size = sizeof(SoundStreamHeader) - audio->header_bytes;
            *second = audio->data;
            *second_size = audio->size;
        } else {
            *first = audio->data;
            *first_size = audio->size;
            *second = 0;
            *second_size = 0;
        }
    } else {
        int free = audio->size - audio->count;
        int put = audio->put;
        if (audio->size - put >= free) {
            *first = audio->data + put;
            *first_size = free;
            *second = 0;
            *second_size = 0;
        } else {
            *first = audio->data + put;
            *first_size = audio->size - audio->put;
            *second = audio->data;
            *second_size = free - (audio->size - audio->put);
        }
    }
}

/* The rest of that function, which the split of the program counts as functions of their own. */
INCLUDE_ASM("asm/overlays", func_L00_002EFCE4);
INCLUDE_ASM("asm/overlays", func_L00_002EFCFC);
