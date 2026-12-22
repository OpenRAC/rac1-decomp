# Audio: sounds, music, speech

Everything goes through 989snd, the sound library of 989 Studios, whose driver runs on the second processor
([sound_driver.md](sound_driver.md)). The game asks for
something and the driver answers later, by calling a function (a callback). The code is in `src/game/audio/`, and as
everywhere a level has its own copy ([architecture.md](architecture.md#2-level-overlays)):

| File | What it holds |
|---|---|
| `sound.c` | sounds: 30 voices, their volume, side, pitch and echo |
| `music.c` | music and speech, streamed from the disc |
| `stream.c` | the driver's answers to `music.c`, and reads from the disc in between; also the steps of a talk, and the controller ports |

The shapes are in `include/structs/voice.h` and `include/structs/music.h`. (assumed) marks what the code does not
prove.

## Sounds

A sound is a `VoiceDefinition`: a number in a bank, two distances with a volume for each, a range for the pitch, and
whether it loops. There are three sets of them, and a function for each:

| Function | Sounds of |
|---|---|
| `Moby_PlaySound(sound, flags, moby)` | the class of the moby |
| `Moby_PlayCommonSound(sound, flags, moby)` | all levels |
| `Moby_PlayLevelSound(sound, flags, moby)` | this level |

The levels have three more (`src/overlays/shared/sound_playback.c`): `Sound_PlayClassSound(sound, flags, moby, class)`
plays a sound of another class, `play_voice` one of this level for a sound box, and `play_footstep` a
footstep. A level has a set of footsteps: four for each kind of ground, for the two feet without and with the
Magneboots.

All of them end in `allocate_voice_slot`, which takes a free voice and gives back its index, or -1. It gives -1 when

- no voice is free. The last four of the 30 are only for the hero, the item in the hand, and the menus;
- the sound would be too soft to hear (below 32 of 1024);
- `VOICE_LOOPS` is asked for a sound that does not loop, or a looping one is asked for without it.

The voice is only marked `VOICE_NEW`. Nothing is sent before the next `sound_update`. Its further states are (`enum
VoiceState`): `VOICE_STARTING` when the command went out, and `VOICE_PLAYING` when the driver answered with the number of
the sound. An answer of 0 means that the sound could not start or is over, and frees the voice. `VOICE_STOP` and
`VOICE_STOPPING` lead to the end.

`VoiceFlags` says how to play it: from the middle, at full volume everywhere, left where the moby was, at an offset
from the moby, without the Doppler effect.

### Each frame

`sound_update` runs near the end of a frame, after the camera:

1. Sends the echo and the volume of each group. In a cutscene the music is silent and the other sounds go to half.
   Under water the music goes to 3/5.
2. Works out how fast the camera moves, from its last four places.
3. For each voice: stops it if it loops and its moby is gone or it is too soft. Otherwise it finds the place, the
   volume for the distance and the speed towards the camera.
4. Tests for walls (below).
5. Sends start, change or stop to the driver, then calls `music_Update`, and lets the commands go.

In a menu, a message or the vendor only step 5 is left for a sound that plays: it asks whether it is over.

Volume: `near_volume` up to `near`, `far_volume` from `far` on, and a value in between, straight or by the square of
the distance (`SOUND_SQUARE_FALLOFF`). With the camera under water, a sound from above it has half the volume, and all
have a lower pitch (by 1524), unless the definition says otherwise.

**Side and pitch.** The side is the angle as the camera sees it; within 2 m the sound moves to the middle. The Doppler
effect is the speed at which the sound comes nearer, turned into a change of pitch by `snd_GetDopplerPitchMod`: speed x
1524 / 741. 1524 is an octave in steps of 1/127 semitone (assumed).

**Walls.** A voice keeps the results of its last 36 tests. A test is a line from a random point near the camera
towards the sound. Up to 18 blocked tests change nothing, above that it gets softer, and with 36 it is silent. A new
sound is tested against six points at once, each counted six times. After that a looping voice is tested every second
frame and the others every fourth. One moby does not block: `SoundVoices.probe_ignore`. Its own code sets it in each
frame, as `sound_update` forgets it.

### Banks, voices of the chip, volumes

`load_audio_bank_by_location` loads a bank from the disc. The chip has 48 voices; music, speech and one more group may
use 24 to 47. The player sets two volumes, music and sound. The groups take 100%, 80% or 70% of them
(`initialize_gameplay_sound_system`).

**Sound boxes.** A level can also have boxes that do something by themselves (`SoundUpdater`). `run_sound_updaters`
runs them once a frame, after the mobys; its name does not fit. The file of the level has their type, and
`set_sound_box_update` puts the function in when the level loads. There are seven types in the finished game, and a level
has only the code of those that it uses (its `sndvtbl`):

| Type | What it does | Levels |
|---|---|---|
| 0 | a sound of the level from one point, while the camera is near; all the time or now and then | all but 4, 6, 7, 15, 16, 17 |
| 1 | a sound from a whole box: full inside, softer outside; all the time or now and then | 1, 5, 8, 9, 11, 12, 13, 14, 16 |
| 2 | a sound now and then at a random place in the box, while the camera is in it | 0, 1, 2, 5, 18 |
| 3 | an echo that gets stronger from one end of the box to the other | 1, 2, 3, 5, 7, 8, 9, 10, 12, 14, 15, 16, 18 |
| 4 | louder the more of 20 places round the camera have ground below them; that it is the wind is (assumed) | 8, 14 |
| 5 | the sound that one hears while the camera is under water | 1, 5, 11, 12, 15, 17, 18 |
| 6 | asks for other music when the hero leaves the box, by the end they leave it at | 1, 2, 3, 4, 5, 7, 8, 12, 14, 16, 18 |

The code of 0 and 2 is in `src/overlays/shared/camera_modes_and_scripts.c`, of 4 in `scoutbot_and_paratrooper.c`, and of
the others in `music_box_voices.c`.

**Echo.** `SoundVoices` holds the type, the depth, the delay and the feedback;
`src/overlays/shared/requested_state_changes.c` marks what is new, and `sound_update` sends it. The checkpoint keeps the
echo too.

## Music

A track has two streams on the disc: a start, and a main part that repeats. Three channels are in `cd_read_state`
(`MusicStreamState`):

| Channel | Field | Plays |
|---|---|---|
| music | `primary` | the start of a track, then its main part |
| speech | `secondary` | one line of speech, or the sound of a cutscene |
| bridge | `transition` | the piece between two tracks |

`Music_QueueTrack(track, bridge)` asks for another track, and -1 as the bridge means none. `music_Update` then does
the change, one step after the other:

| `crossfade_state` | What happens |
|---|---|
| `CROSSFADE_BRIDGE_STARTS` | the bridge starts to play; its driver answer says how long it is |
| `CROSSFADE_FADE_OUT` | the old track fades out in the first quarter of that time |
| `CROSSFADE_LOAD` | the old track is stopped, the new one loads |
| `CROSSFADE_WAIT` | the new one is ready, and starts in the last quarter of the bridge |
| `CROSSFADE_END` | until the bridge is over |

`music_Pause` and `music_Unpause` stop and go on, for the messages that stop the game; `music_Stop` ends everything at
once.

## Speech

`music_start_track_by_id` loads speech by number. The range says which table on the disc it is in, and each range has
a function of its own:

| Number | What |
|---|---|
| below 10000 | the sound of a cutscene, in the language of the player |
| 10000, 20000, 60000 and up | other speech, for example of a vendor (10036), of Fred on Blarg (20000) and of the helper in the pause menu (60000) |
| 30000 and up | the voice of the help desk; plays silently when the player turned it off |
| 40000 and up | the sounds of the scenes with the ship |
| 50000 and up | other speech, with a file for each language |

It loads and waits. `continue_audio_stream_if_ready` lets it sound and gives 0 while it is not loaded, so that the
picture and the voice start together: a scene waits for it.

## Reading from the disc

The driver streams from the disc all the time, so the game must not read behind its back. `start_audio_stream_read`
asks the driver to read, `Load` waits for it and keeps the music going, and `finish_audio_stream_read` is the answer.
A read that failed is asked for again by `music_Update`. `submit_audio_stream_io_request` reads without the driver,
for the time when it is not loaded.

## Talks

`show_dialog_step` (`stream.c`) is one step of a talk: it shows the text of the step, or goes to another step when
the hero has, or does not have, what this one asks for (an item, bolts, a gold bolt). `DialogState` in
`include/structs/dialog.h` holds the steps.
