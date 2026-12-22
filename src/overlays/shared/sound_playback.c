/* The level programs' own functions to play and stop sounds; the rest is in src/game/audio/sound.c. Then the
   function that finds the update of a sound box, and the hero's ship that stands in the level. Starts at
   0x0028EB98 (was sound_0028EB98.c). */
#include "common.h"
#include "enums/text_id.h"
#include "structs/moby.h"
#include "callees.h"
#include "include_asm.h"
#include "structs/hero.h"
#include "structs/voice.h"
#include "overlays/shared/help_message_removal.h"
#include "asm_functions/executable.h"
#include "overlays/shared/cutscene_and_movie_playback.h"
#include "enums/moby_class.h"
#include "enums/level.h"
#include "enums/game_mode.h"
#include "enums/item_id.h"
#include "enums/special_item.h"
#include "game/render/draw.h"
#include "game/math/fastfunc.h"
#include "game/system/space.h"
#include "game/moby/mobyutil.h"
#include "structs/pad.h"

extern Hero g_hero;
extern SoundVoices voice_pool;

/* Whether voice INDEX plays a sound of MOBY, or is about to. -1 is no voice. */
int voice_is_playing(Moby *moby, int index) {
    if (index >= 0) {
        VoicePoolRow *row = VOICE_ROW(index);
        if (row->owner == moby) {
            int state = row->state;
            if (state == VOICE_STARTING || state == VOICE_PLAYING)
                return 1;
        }
    }
    return 0;
}

/* Stops the sound of a voice; the twin in the main program is release_voice_slot. INDEX may be -1: none. */
void Sound_StopSlot(int index) {
    if (index >= 0) {
        VoicePoolRow *row = VOICE_ROW(index);
        int state = row->state;
        if (state == VOICE_NEW) {
            row->owner = 0;
            row->owner_context = 0;
            row->state = VOICE_FREE;
        } else if (state != VOICE_FREE && state != VOICE_STOPPING) {
            row->state = VOICE_STOP;
        }
    }
}

/* The rest of that function, from its second test on (config/overlays/joined.tsv). */
INCLUDE_ASM("asm/overlays", func_L00_0028EC28);

extern unsigned char g_class_slot[] NOT_SDA;
extern MobyClass *moby_class_headers[] NOT_SDA;

/* Plays sound SOUND of the moby class OCLASS at MOBY, which may be of another class. Returns the index of the voice, or
   -1. */
int Sound_PlayClassSound(int sound, int flags, Moby *moby, int oclass) {
    MobyClass *cls = moby_class_headers[g_class_slot[oclass]];
    VoicePoolRow *row;
    int voice;
    if (cls == 0) {
        return -1;
    }
    if (sound >= cls->sound_count) {
        return -1;
    }
    voice = allocate_voice_slot(cls->sounds + sound, flags, moby, 0, VOICE_MAX_VOLUME);
    if (voice >= 0) {
        row = VOICE_ROW(voice);
        row->owner = moby;
        row->linked_index = sound;
    }
    return voice;
}

extern int level_sound_slot_count MACRO_ADDR;
extern VoiceDefinition *level_sound_slots MACRO_ADDR;

/* Plays sound SOUND of the level for a sound box, at the place of the box. Returns the index of the voice, or -1. */
int play_voice(int sound, int flags, SoundUpdater *box, int volume) {
    int voice;
    if (sound >= level_sound_slot_count)
        return -1;
    voice = allocate_voice_slot(level_sound_slots + sound, flags, 0, &box->box.pos, volume);
    if (voice >= 0) {
        VoicePoolRow *row = VOICE_ROW(voice);
        row->owner_context = (s32)box;
        row->linked_index = sound;
    }
    return voice;
}

extern unsigned char l00_grouped_voice_definition_offsets_by_level[];
/* KEPT: a name of its own, for the way in which the address is made. */
extern int g_current_level_index_m __asm__("D_0015EE84") MACRO_ADDR;
extern int grouped_voice_definition_base_index MACRO_ADDR;

/* Plays the sound of a footstep. Each level has its own set of them: four for each kind of GROUND, one for each FOOT
   without and with the Magneboots. Returns the index of the voice, or -1. */
int play_footstep(int ground, int foot, int magneboots, int flags, Moby *moby) {
    int sound = l00_grouped_voice_definition_offsets_by_level[g_current_level_index_m] + ground * 4 + foot * 2 +
                magneboots + grouped_voice_definition_base_index;
    int voice;

    if (sound >= level_sound_slot_count) {
        return -1;
    }
    voice = allocate_voice_slot(level_sound_slots + sound, flags, moby, 0, VOICE_MAX_VOLUME);
    if (voice >= 0) {
        VoicePoolRow *row = VOICE_ROW(voice);
        row->owner = moby;
        row->linked_index = sound;
    }
    return voice;
}

LINKER_REMNANT("asm/overlays", func_L00_0028F208);

/* Bends the pitch of a voice; sound_update sends it to the sound driver. Returns 1. */
int Sound_SetPitchBend(int index, int bend) {
    VoicePoolRow *row = VOICE_ROW(index);
    row->pitch_bend = bend;
    return 1;
}

/* Which function each type of sound box has. */
typedef struct {
    int type; /* -1: the end */
    int update;
} SoundUpdaterType;
extern SoundUpdaterType sound_box_updates[];

/* Gives a sound box from the file of the level its function. In the file the type is 16 bits; the row of the table goes
   behind it. */
void set_sound_box_update(short *box) {
    int i;
    for (i = 0; sound_box_updates[i].type != -1 && sound_box_updates[i].type != box[0]; i++) {
    }
    box[1] = i;
    ((SoundUpdater *)box)->update = (void *)sound_box_updates[i].update;
}

/* The answer of the sound driver to the start of a sound; the twin in the main program is voice_start_callback.
   HANDLE is 0 when the sound could not start. */
void level_voice_start_callback(int handle, long long address) {
    SoundVoice *voice = (SoundVoice *)(int)address;
    if (voice == 0)
        return;
    voice->handle = handle;
    if (handle != 0) {
        if (voice->state == VOICE_STARTING)
            voice->state = VOICE_PLAYING;
    } else {
        voice->moby = 0;
        voice->owner_context = 0;
        voice->state = VOICE_FREE;
    }
}

/* The end of that function: its return. */
INCLUDE_ASM("asm/overlays", func_L00_0028F410);

extern char gSpecialItems[];
extern char pad0_pressed[];
extern unsigned char gHaveMorphORay[] NOT_SDA; /* item_available from ITEM_MORPH_O_RAY on */
extern unsigned char level_available_base[] NOT_SDA; /* level_available from LEVEL_KERWAN on */
extern short ship_index[] NOT_SDA; /* SpaceFlight.ship_model and SpaceFlight.skip */
extern char g_debug_camera[];
extern char ship_entry_point_offsets[] NOT_SDA; /* a place beside each ship */
extern int ship_level_exit_requested MACRO_ADDR;
extern int level_game_mode MACRO_ADDR;

#define SHIP_MODEL ship_index[0]
#define SKIP_BOARDING ship_index[1]
#define HAS_MAGNEBOOTS gHaveMorphORay[ITEM_MAGNEBOOTS - ITEM_MORPH_O_RAY]
#define POKITARU_OPEN level_available_base[LEVEL_POKITARU - LEVEL_KERWAN]

#define PROMPT_SHIP 2 /* number of the question for the help window */
#define SHIP_PLAYS_SCENES 42 /* Moby.state */
#define DEG_PER_TICK 0.024543693f /* 2 pi / 256 */

/* Scenes and a movie of Orxon. */
#define SCENE_CLANK_LEAVES 9
#define SCENE_AFTER_MAGNEBOOTS 4
#define SCENE_POKITARU_1 5
#define MOVIE_POKITARU 11
#define SCENE_POKITARU_2 6

typedef struct ShipVars {
    u8 pad00[12];
    s16 near_entry; /* 0x0C: 1 while the hero stands where they can get in */
} ShipVars;

/* The hero's ship in the level: its lights pulse, and next to it the player can press Triangle to leave the level.
   When Clank comes back to it alone on Orxon, the scenes for what he has found play first, one after the other,
   each only once in a game; then the map with the planets opens, without most of the scene in which the hero gets
   in. */
void update_hero_ship(Moby *ship) {
    ShipVars *vars = (ShipVars *)ship->pvars;
    float *ship_pos;
    float entry[4];
    int light;
    int one;
    unsigned char *q; /* KEPT: one variable for the place of the hero and the special items */

    if (ship->state != SHIP_PLAYS_SCENES) {
        if (ship->visible != 0) {
            ship->command += 2;
            light = (int)(FastCos(IntToFloat((unsigned char)ship->command - 128) * DEG_PER_TICK) * 50.0f) + 150;
            if (ship->oclass == MOBY_CLASS_HERO_SHIP_PURPLE) {
                ship->glow_color = (light >> 1) | (light << 8) | (light << 16);
            } else {
                ship->glow_color = light | (light << 8) | (light << 16);
            }
            AddDrawCallback(render_environment_mapped_object, ship);
            if (vec_distance_xy(&ship->pos, g_debug_camera) < 32.0f) {
                AddDrawCallback(draw_light_flare, ship);
            }
        }
        ship_pos = (float *)(&ship->pos);
        if (vars->near_entry != 0) {
            /* A little further out than in, so that it does not flicker. */
            transform_vector_by_basis(entry, ship_entry_point_offsets + SHIP_MODEL * 16, &ship->rot_row0);
            FastVecAdd(entry, entry, ship_pos);
            if (fast_vec_dist(entry, &g_hero.motion.pos) > 4.1f) {
                vars->near_entry = 0;
            }
        } else {
            q = &g_hero.motion.pos;
            if (vec_distance_xy(ship_pos, q) < 6.0f) {
                transform_vector_by_basis(entry, ship_entry_point_offsets + SHIP_MODEL * 16, &ship->rot_row0);
                FastVecAdd(entry, entry, ship_pos);
                if (fast_vec_dist(entry, q) < 4.0f) {
                    vars->near_entry = 1;
                }
            }
        }
        if (ship->flags & MOBY_HIDDEN) {
            vars->near_entry = 0;
        }
        if (vars->near_entry != 0) {
            int asked = try_set_help_message(PROMPT_SHIP, TEXT_ASK_ENTER_SHIP) != 0;
            if ((*(int *)pad0_pressed & PAD_TRIANGLE) && asked) {
                if (g_current_level_index_m == LEVEL_ORXON && g_hero.vehicle_mode == HERO_AS_CLANK) {
                    ship->state = SHIP_PLAYS_SCENES;
                    ship->flags |= MOBY_HIDDEN | MOBY_NO_ANIM;
                    start_scene(SCENE_CLANK_LEAVES);
                } else {
                    remove_help_message_for_selector(PROMPT_SHIP);
                    ship_level_exit_requested = 1;
                    SKIP_BOARDING = 0;
                }
            }
        }
    } else {
        if (level_game_mode != GAME_MODE_CUTSCENE) {
            q = gSpecialItems;
            if (q[SPECIAL_ITEM_ORXON_SAW_MAGNEBOOTS] == 0 && HAS_MAGNEBOOTS != 0) {
                start_scene(SCENE_AFTER_MAGNEBOOTS);
                q[SPECIAL_ITEM_ORXON_SAW_MAGNEBOOTS] = 1;
            } else if ((q = gSpecialItems)[SPECIAL_ITEM_ORXON_SAW_POKITARU_1] == 0 && POKITARU_OPEN != 0) {
                start_scene(SCENE_POKITARU_1);
                q[SPECIAL_ITEM_ORXON_SAW_POKITARU_1] = 1;
            } else if ((q = gSpecialItems)[SPECIAL_ITEM_ORXON_SAW_INFOBOT] == 0 && POKITARU_OPEN != 0) {
                PlayMovieEntryIfIdle(MOVIE_POKITARU);
                q[SPECIAL_ITEM_ORXON_SAW_INFOBOT] = 1;
            } else if ((q = gSpecialItems)[SPECIAL_ITEM_ORXON_SAW_POKITARU_2] == 0 && POKITARU_OPEN != 0) {
                start_scene(SCENE_POKITARU_2);
                q[SPECIAL_ITEM_ORXON_SAW_POKITARU_2] = 1;
            } else {
                ship->state = 0;
                ship->flags &= ~(MOBY_HIDDEN | MOBY_NO_ANIM);
                one = 1;
                SKIP_BOARDING = one;
                ship_level_exit_requested = one;
            }
        }
    }
}
