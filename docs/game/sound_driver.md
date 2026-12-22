# The sound driver (989snd)

The game plays every sound through 989snd, the library of 989 Studios. Its EE half is `src/core/sound/989snd.c`; the
other half is a module on the IOP, which has the sound chip and makes the sound. The game's own layer on top is
`src/game/audio/`: `sound.c` for sounds in the world, `music.c` and `stream.c` for music and speech from the disc, and
`src/game/movie/audiodec.c` for movies.

Tags: (seen in game code) is what the matched C does; statements without a tag are that. (public) comes from public
documents: ps2sdk and the public PC port of Jak and Daxter (jak-project), which uses the same library. (assumed) has no
proof. The IOP module was not read.

## How a command goes to the IOP

The IOP module is an RPC server with two numbers: `0x123456` takes commands and `0x123457` loads banks and reads the
disc.

- Commands are collected. There are two batches of 0x1000 bytes with room for 256 commands. A batch is a count, then
  for each command its number and its size (16 bits each) and its data, filled up to 4 bytes.
- `snd_FlushSoundCommands` sends the batch as one call, command 77, and the game goes on with the other batch. The next
  batch waits until the answers of this one are there.
- The IOP writes the answers to a buffer: -1, one word for each command, -1. The two marks show that it is complete.
- Most functions with `_CB` at the end take a callback and a 64-bit argument. When the answers are there,
  `snd_FlushSoundCommands` runs the callback of each command with its answer.
- `snd_SendIOPCommandAndWait` sends one command by itself and waits for the answer.
- A command without data and callback goes at once when nothing is waiting.

`sound_update` holds the batches back during the frame and lets them go once per frame
(`snd_release_command_batches`, then `snd_hold_command_batches`). So all commands of a frame reach the IOP
together, and a sound starts at the earliest one frame after the game asked for it (assumed).

## Commands

| Number | Command | Function |
|---|---|---|
| 0 | start | `snd_StartSoundSystem` |
| 3 | load a bank from the disc | `snd_BankLoadByLoc` |
| 6 | unload a bank | `snd_UnloadBank` |
| 8 | connect banks | `snd_ResolveBankXREFS` |
| 9 | volume of a group | `snd_SetMasterVolume` |
| 11 | mono or stereo | `snd_SetPlaybackMode` |
| 13 | mixer mode | `snd_set_mixer_mode` |
| 16 | automatic reverb | `snd_AutoReverb` |
| 17 | play a sound | `snd_play_sound_vol_pan_pmpb` |
| 21, 24 | stop a sound, all sounds | `snd_stop_sound`, `snd_StopAllSounds` |
| 22, 23 | pause groups, go on | `snd_PauseAllSoundsInGroup`, `snd_ContinueAllSoundsInGroup` |
| 25 | does it still play? | `snd_SoundIsStillPlaying_CB` |
| 33 | change volume, pan, pitch | `snd_set_sound_params_cb` |
| 42 | start streaming | `snd_InitVAGStreamingEx` |
| 44 | play a stream | `snd_PlayVAGStreamByLocEx_CB` |
| 45, 46 | pause a stream, go on | `snd_PauseVAGStream`, `snd_ContinueVAGStream` |
| 50, 79 | time left, is it loaded? | `snd_GetVAGStreamTimeRemaining_CB`, `snd_IsVAGStreamBuffered_CB` |
| 52 | stop all streams | `snd_StopAllStreams` |
| 54, 55, 56 | is the disc free, break, read | `snd_StreamSafeCheckCDIdle`, `snd_StreamSafeCdBreak`, `snd_StreamSafeCdRead` |
| 59-62, 90, 91 | sound of a movie | `snd_init_movie_sound`, `snd_close_movie_sound`, `snd_ResetMovieSound`, `snd_StartMovieSound`, `snd_UpdateMovieADPCM`, `snd_GetMovieNAX` |
| 77 | a batch of commands | `snd_SendCurrentBatch` |
| 78 | voices of a group | `snd_SetGroupVoiceRange` |
| 80, 81 | set reverb, reserve its memory | `snd_set_reverb_ex`, `snd_PreAllocReverbWorkArea` |
| 87 | load a bank from EE memory | `snd_BankLoadFromEE_CB` |

The numbers are in `enum SndIopCommand`, except 3, 77 and 87.

## Volume groups

| Group | For | Voices of the sound chip |
|---|---|---|
| 0 | sounds; half as loud in a cutscene | any |
| 1 | music, with the pieces between two tracks; silent in a cutscene, 3/5 under water | 24-47 |
| 2 | speech | 24-47 |
| 3 | sounds (assumed); half as loud in a cutscene | any |
| 4 | not known: no stream of the game uses it | 24-47 |
| 5 | movies | any |

The sound chip has 48 voices. The volume of a group goes up to 1024. From the volume that the player chose for sounds,
groups 0 and 2 get 8/10, groups 3 and 4 get 7/10 and group 5 all of it; music has its own setting.

## Sounds in the world

The pool of 30 voices, the volume by distance, walls, and the Doppler effect are the game's work: see
[audio.md](audio.md#sounds). To the driver goes only what changed, in one command (33) with a mask: 1 volume, 6 pan, 8
pitch, 16 pitch bend.

The level sets the reverb (type, depth, delay, feedback) on the second half of the sound chip.

## Streams: music and speech

`music.c` asks at the start for four streams with 61440 bytes of buffer each, and uses three channels of its own: music,
speech, and the piece between two tracks. How it changes the track and finds speech is in [audio.md](audio.md#music).

A stream can wait: with flag 1 it loads and stays paused until `snd_ContinueVAGStream`. So speech starts at the moment
its scene does. Flag 4 repeats the stream, and 32 says that it comes from the disc (assumed).

## Who has the disc

While streaming is on, the IOP module owns the drive. A read by the EE in between would stop the music. So every read of
the game goes through `snd_StreamSafeCdRead`, which hands it to the module, and asks after it with
`snd_StreamSafeCdSync`. Before streaming is on, the same functions call `libcdvd`
([disc_and_memory_card.md](disc_and_memory_card.md#reads-from-the-disc)). Banks are also loaded one at a time, and not
while a read goes on.

## Movies

A movie's sound is already in the format of the sound chip (ADPCM). `audiodec.c` copies it in blocks to
a ring in the IOP's memory and tells the driver with command 90 where the new bytes are. The first and the last block of
the ring carry the marks that make the chip repeat it. See [movie.md](movie.md).
