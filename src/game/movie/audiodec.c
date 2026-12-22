/*
 * The sound of a film: a ring that is filled from the file and sent in blocks to the IOP, where the sound driver
 * plays it.
 */
#include "common.h"
#include "callees.h"
#include "structs/misc.h"
#include "structs/movie.h"
#include "asm_functions/executable.h"
#include "core/sound/989snd.h"

extern char *movie_adpcm_staging_buf MACRO_ADDR;
/* Makes an empty ring for the sound. `staging` is one block, for what goes to the IOP. */
int audioDecCreate(char *audio, void *data, int size, char *staging) {
    AudioDec *dec = (AudioDec *)audio;

    FastMemZero16(&dec->header, 32);
    dec->data = data;
    dec->size = size;
    dec->mode = 3;
    dec->state = AUDIO_WAITS_FOR_HEADER;
    dec->header_bytes = 0;
    dec->put = 0;
    dec->count = 0;
    dec->total_bytes = 0;
    dec->sent_bytes = 0;
    dec->unk_58 = 0;
    dec->unk_5C = 0;
    dec->iop_put = 0;
    movie_adpcm_staging_buf = staging;
    dec->iop_size = AUDIO_BLOCK;
    dec->iop_data = snd_init_movie_sound(AUDIO_BLOCK, AUDIO_IOP_SIZE, AUDIO_BLOCK, 0, 5, 3);
    if (dec->iop_data < 0)
        return 0;
    return 1;
}

/* Gives the memory of the IOP back. */
int audioDecDelete(AudioDec *audio) {
    snd_close_movie_sound();
    return 1;
}

LINKER_REMNANT("asm/remnants/text", func_0023C080);

/* Starts the sound. */
void audioDecStart(AudioDec *audio) {
    snd_StartMovieSound(audio->iop_data, audio->iop_size / AUDIO_BLOCK * AUDIO_BLOCK, audio->unk_5C, audio->header.rate,
                        audio->header.channels);
    audio->state = AUDIO_PLAYS;
}

/* Stops the sound and empties the ring. */
void audioDecReset(volatile AudioDec *audio) {
    snd_ResetMovieSound();
    audio->unk_5C = 0;
    audio->state = AUDIO_WAITS_FOR_HEADER;
    audio->header_bytes = 0;
    audio->put = 0;
    audio->count = 0;
    audio->total_bytes = 0;
    audio->sent_bytes = 0;
    audio->unk_58 = 0;
}

/* Gives the two places where new bytes can go: first the header and then the ring, or the two free parts of the
   ring. */
void audioDecBeginPut(AudioDec *audio, unsigned char **first, int *first_size, unsigned char **second,
                      int *second_size) {
    if (audio->state == AUDIO_WAITS_FOR_HEADER) {
        if (audio->mode != AUDIO_HAS_NO_HEADER) {
            *first = (unsigned char *)audio + (audio->header_bytes + (int)&((AudioDec *)0)->header);
            *first_size = sizeof(SoundStreamHeader) - audio->header_bytes;
            *second = audio->data;
            *second_size = audio->size;
            return;
        }
        *first = audio->data;
        *first_size = audio->size;
    no_second:
        *second = 0;
        *second_size = 0;
        return;
    } else {
        int free = audio->size - audio->count;
        if (audio->size - audio->put >= free) {
            *first = audio->data + audio->put;
            *first_size = free;
            goto no_second;
        }
        *first = audio->data + audio->put;
        *first_size = audio->size - audio->put;
        *second = audio->data;
        *second_size = free - (audio->size - audio->put);
        return;
    }
}

/* Says how many bytes were put there. */
void audioDecEndPut(AudioDec *audio, int bytes) {
    if (audio->state == AUDIO_WAITS_FOR_HEADER) {
        if (audio->mode != AUDIO_HAS_NO_HEADER) {
            int used;
            {
                int missing = sizeof(SoundStreamHeader) - audio->header_bytes;
                missing = missing < bytes ? missing : bytes;
                used = missing;
            }
            audio->header_bytes += used;
            if (audio->header_bytes >= (int)sizeof(SoundStreamHeader))
                audio->state = AUDIO_FILLS;
            bytes -= used;
        } else {
            audio->state = AUDIO_FILLS;
        }
    }
    audio->size = audio->size / AUDIO_BLOCK * AUDIO_BLOCK;
    audio->put = (audio->put + bytes) % audio->size;
    audio->count += bytes;
    audio->total_bytes += bytes;
}

/* Whether the IOP has enough to start. */
int audio_dec_is_preset(AudioDec *audio) {
    return audio->sent_bytes >= AUDIO_IOP_SIZE;
}

extern void sendADPCM(AudioDec *);

/* Sends what the IOP has room for, once the header is there. */
void audioDecSend(AudioDec *audio) {
    if (audio->state) {
        sendADPCM(audio);
    }
}

/* What sce_sif_set_dma takes. */
typedef struct SifTransfer {
    int src;
    int dst;
    int size;
    int mode;
} SifTransfer;

/* Copies a block to the IOP, waits for it, and hands it to the sound driver with its place. */
void sendToSPU(AudioDec *audio, unsigned char *data, int size, int place) {
    SifTransfer transfer;
    unsigned int id;
    flush_cache(0);
    transfer.src = (int)data;
    transfer.dst = audio->iop_data;
    transfer.size = size;
    transfer.mode = 0;
    while ((id = sce_sif_set_dma(&transfer, 1)) == 0) {
    }
    while (sce_sif_dma_stat(id) >= 0) {
    }
    snd_UpdateMovieADPCM(size, place);
}

/* The second byte of 16 in the sound format of the PS2: where the SPU repeats. */
#define ADPCM_REPEATS_HERE 6
#define ADPCM_REPEATS 2
#define ADPCM_LAST 3

/* Sends blocks to the IOP as long as it has room and all channels have one. In the file the channels take turns; here
   each gets a part of its own. The last and the first block of the buffer in the IOP tell the SPU to play it again
   and again. */
void sendADPCM(AudioDec *audio) {
    int room;
    int channel;
    int done;
    int room_after;
    unsigned char *src;
    unsigned char *dst;
    int i;
    int end;

    room = 0;
    switch (audio->state) {
        case AUDIO_FILLS:
            if (audio->count < AUDIO_IOP_SIZE) {
                return;
            }
            room = AUDIO_IOP_SIZE - audio->sent_bytes;
            break;
        case AUDIO_PLAYS:
            room = (snd_GetMovieNAX() - audio->iop_put) & (AUDIO_IOP_SIZE - 1);
            break;
        case AUDIO_STOPPED:
            return;
    }
    while (room >= AUDIO_BLOCK && audio->count >= (audio->header.channels * AUDIO_BLOCK)) {
        room_after = room - AUDIO_BLOCK;
        for (channel = 0; channel < audio->header.channels; channel++) {
            done = 0;
            src = audio->data + (audio->put - audio->count + audio->size) % audio->size;
            src += channel * audio->header.interleave;
            dst = (unsigned char *)movie_adpcm_staging_buf;
            do {
                for (i = 0; i < audio->header.interleave; i++) {
                    *dst++ = *src++;
                    done++;
                }
                src += audio->header.interleave * (audio->header.channels - 1);
            } while (done < AUDIO_BLOCK);
            if (audio->iop_put + AUDIO_BLOCK == AUDIO_IOP_SIZE) {
                movie_adpcm_staging_buf[AUDIO_BLOCK - 15] = ADPCM_LAST;
            }
            if (audio->iop_put == 0) {
                char *block = movie_adpcm_staging_buf;
                block[1] = ADPCM_REPEATS_HERE;
                block[17] = ADPCM_REPEATS;
            }
            sendToSPU(audio, (unsigned char *)movie_adpcm_staging_buf, AUDIO_BLOCK,
                      channel * AUDIO_IOP_SIZE + audio->iop_put);
        }
        end = audio->iop_put + AUDIO_BLOCK;
        audio->iop_put = end % AUDIO_IOP_SIZE;
        audio->count -= audio->header.channels * AUDIO_BLOCK;
        audio->sent_bytes += AUDIO_BLOCK;
        room = room_after;
    }
}
