# The disc and the memory card

How the game starts its libraries, how it finds and reads files on the disc, and how it saves. The code is in
`src/game/system/initonce.c`, `src/game/audio/stream.c`, `src/game/system/memcard.c`, and in the libraries under
`src/core/cdvd/`, `src/core/storage/` and `src/core/mc/` ([core.md](core.md)).

Tags: (seen in game code) is what the matched C does; statements without a tag are that. (public) comes from ps2sdk's
headers and sources. (assumed) has no proof. Nothing was watched in the running game.

## Start

`InitOnce` runs once, in this order:

1. Resets VIF1, the GIF and the DMA channels, starts `libcdvd` and waits for the disc.
2. Restarts the IOP with the image on the disc, `IOPRP243.IMG`, waits until it is up, and starts the RPC layer, the
   IOP memory and `libcdvd` again. The media is set to DVD.
3. Reads sector 289. A letter in it says whether the disc is for NTSC (`N`) or PAL; the letters of the product code
   there make the name of the save folder.
4. Sets the video mode.
5. Reads the table of contents, `disc_table`: 0x2960 bytes from sector 1500.
6. Reads the IOP modules (`disc_table.iop_modules`), unpacks them and starts numbers 0, 1, 2, 3, 4, 5, 5, 7, 8 and 6.
   Number 5 is started twice, which is in retail.
7. Opens the controllers, installs the V-sync callback, sets up the memory, the memory card, the drawing and the sound.
8. Reads the console's language: French, German, Spanish and Italian are used, all others become English.

## Files on the disc

The game does not use the disc's file system. `disc_table` (`include/structs/disc.h`) holds the first sector and the
size of every file: level archives, maps, music and speech, movies, texts, animations. A sector has 2048 bytes. Files that
depend on the language have six entries, and movies have one entry for 50 Hz and one for 60 Hz.

A level archive starts with a table of its own. `load_level_archive_table` reads it: 0x2434 bytes to the memory at
`pad_globals_base`.

## Reads from the disc

`libcdvd` knows two kinds of commands (public). N commands move the disc: a read. S commands are short questions: the
last error, the clock, stop. Each kind has its own server on the IOP and its own semaphore, so a question can be asked
during a read.

A read has four steps: `sceCdRead` starts it, `sceCdSync` tells when it is over, `sceCdGetError` tells how it went, and
the game starts again after an error. The game does this in three ways:

| When | How | Waits |
|---|---|---|
| start of the program, start of a level | `storage/wad.c`: 32 tries for each sector, V-sync between two looks, again until it works | yes |
| in the game | `start_audio_stream_read`, over 989snd, which shares the drive with the music; `music_Update` looks after it and starts it again after an error | no |
| in the game, needed at once | `Load`: the same, and keeps the music going until it is done | yes |

`request_audio_stream_break` stops a read that is no longer needed. The movie player has a thread of its own that reads
with `libcdvd` directly (`movie/strfile.c`); the game stops all sounds and the music before a film.

Two functions in `cdvd/callbacks.c` tell whether the drive is busy: `sce_cd_sync` looks at N commands and is `sceCdSync`; `sce_cd_sync_s` looks at S commands and is `sceCdSyncS`.

## Memory card

`libmc` starts one job at a time on the IOP and `sceMcSync` gives its result later. `memcard_update_state` is built on
that: a state machine that takes one step per call, once a frame. While a job of `libmc` is running (`busy` is 1) it only
asks whether it is done. `state` is the step (`enum CardStep`, `include/structs/memcard.h`), `sub` the part of the step: each kind
of step has its own enum there, such as `CREATE_STEP_WRITE_ICON` or `LOAD_STEP_READ_LEVEL`.

Only the card in the first port is used. With no job the game asks for the card's type, free space and format every 11
frames, so it notices when the card is taken out. The menus ask for work by putting a job in `memory_card_state.job`:

| Job | What happens |
|---|---|
| `CARD_FORMAT` | formats the card, when it is not formatted |
| `CARD_LOOK_FOR_SAVES` | lists the folder; it is good when all ten entries are there with the right names and have together 350 or 351 KB; then reads the head of each of the five saves for the menu |
| `CARD_CREATE_SAVE` | makes the folder with `icon.sys`, the icons and five empty saves; needs 350 KB. The empty save comes from the disc |
| `CARD_JOB_LOAD` | reads the save in slot `save_index` into memory |
| `CARD_SAVE_GAME` | writes the data of the game and of the level that the hero was in, over the old ones; `memcard_Save` prepares them |
| `CARD_JOB_SAVE` | writes a whole save from memory (`buf`) |
| `CARD_DELETE_SAVE` | deletes the files and then the folder. No code seen here asks for it |
| `CARD_UNFORMAT`, `CARD_READ_EMPTY_SAVE` | take the format away; read the empty save. No code seen here asks for them |

After each job the state goes back to `CARD_GET_INFO`.

When something fails, `error` gets a number that says where (`enum CardError` has a name for each). The results of
`libmc` that the game tells apart are -2 no format, -3 full, -4 not found, -5 not allowed and -7 too many open files. Each group has
one number for each answer of the card:

| Numbers | Where |
|---|---|
| 1, 2 | format, unformat |
| 3, 4 | looking for saves |
| 6 to 13 | making the folder: 6 not formatted, 7 no room, 10 cannot open, 11 only a part written |
| 14 to 18 | deleting |
| 19 to 28 | loading: 21 not allowed, 22 no file, 24 not formatted, 27 only a part read |
| 29 to 38 | saving, in the same order |
| 39 to 45 | writing a whole save |
| 10000 to 10006 | reading the sizes of the first save |
| 10007, 10008 | the save on the card is outdated |
| 10010 | a job with no card |

Bug of the game: when the data of the level fails to write, two answers give 24 and 28 in place of 34 and 38.

What the player sees is another state machine, `mode_freeze_state`: [ui.md](ui.md#the-memory-card).

### The folder

The folder is named after the disc, `BESCES-50916RATCHET` for PAL. It holds `icon.sys`, `static.ico`, `save0.bin` to
`save4.bin`, and a file with the name of the folder: 15 KB of the memory from `g_current_level_index` on, which no code
seen here reads again.

### What a save holds

| Bytes | What |
|---|---|
| 8 | the size of the game's part and of one level's part |
| game | the values listed in `mc_gamedata` |
| 20 x level | the values listed in `mc_leveldata`, for each level |

Each of the 21 parts starts with its length and a checksum. Then come its values, one after the other: the value's
number, its size and its bytes, filled up to four. Number -1 ends the list. `memcard_PrepData` writes a part and
`memcard_RestoreData` reads one: it looks each value up by its number, so the order may change between versions of the
game, it copies what fits, and it counts values that are missing or have another size.

The checksum is a CRC of 16 bits with the polynomial 0x1F45. For a part of more than 0x1800 bytes it is 0, and
`memcard_TestChecksum` takes a 0 as wrong.

When the two sizes at the front differ from the ones that the game works out, the save is of another version:
`memcard_RestoreGame` does nothing, and the file is not written to any more.

The values of the game (`mc_gamedata`, read from the executable of PAL v2.00):

| Number | Bytes | Global |
|---|---|---|
| 0 | 4 | `g_current_level_index` |
| 1 | 4 | `gBolts` |
| 2 | 4 | `challenge_mode_count` |
| 3 | 4 | `game_clock_ticks` |
| 4 | 8 | `save_clock_time` |
| 5 | 128 | `gSpecialItems` |
| 7 | 12 | `gCheats`, the cheats that are on |
| 8 | 32 | `gSkillPoints` |
| 9 | 148 | `weapon_ammo_counts` |
| 10 | 37 | `item_available` |
| 11 | 37 | `items_acquired` |
| 12 | 12 | `vendor_stock` |
| 13 | 32 | `quick_select_items` |
| 14 | 20 | `level_available` |
| 15 | 1936 | `global_map_points` |
| 16 | 1184 | `help_records` |
| 17 | 288 | `usage_stats` |
| 18 | 296 | `item_usage_entry20_base`, a row for each of the 37 items. They lie behind the 20 rows of the levels (3007) |
| 19 | 4 | `hero_max_health` |
| 20 | 80 | `gGalaxyList` |
| 21 | 4 | `quick_swap_item` |
| 22 | 4 | `wrench_in_hand` |
| 23 | 4 | `thruster_pack_chosen` |
| 24 | 4 | `D_0015EE9C`, no name yet |
| 25 | 4 | `opt_cam_invert` |
| 26 | 4 | `invert52` |
| 27 | 4 | `D_0015EEE4`, the third camera option: how fast the camera behind the hero turns (three speeds) |
| 28 | 1 | `gHelpDeskVoice` |
| 29 | 1 | `gHelpDeskText` |
| 30 | 40 | `gold_weapon_purchased` |
| 31 | 4 | `challenge_mode` |
| 32 | 28 | `chosen_items` |
| 33 | 1 | `subtitles_enabled` |
| 34 | 4 | `playback_mode` |
| 35 | 4 | `music_volume` |
| 36 | 4 | `sound_volume` |
| 37 | 12 | `selector_available`, the cheats that the player has unlocked |
| 1000 | 148 | `weapon_ammo_bought_totals` |
| 1001 | 148 | `weapon_ammo_pickup_totals` |
| 1002 | 148 | `weapon_ammo_used_counts` |
| 1003 | 4 | `gameplay_event_frame_count`, the time played |
| 1004 | 4 | `hero_hit_count` |
| 1005 | 4 | `hero_death_count` |
| 1008 | 4 | `active_play_frame_count` |
| 1009 | 4 | `counted_bolts_total` |
| 1010 | 150 | `help_history` |
| 1011 | 4 | `help_history_count` |

The values of a level (`mc_leveldata`), each an array with a row for each level:

| Number | Bytes for a level | Global |
|---|---|---|
| 3001 | 1 | `level_visit_state`: 0 not visited, 1 visited, 2 finished |
| 3002 | 2048 | `map_coverage_pages` |
| 3003 | 4 | `gold_bolts_collected` |
| 3004 | 16 | `saved_mission_state` |
| 3005 | 256 | `level_moby_killed` |
| 3006 | 256 | `bolt_source_stats` |
| 3007 | 8 | `item_usage` |
| 3008 | 16 | `buried_bolt_states` |
| 4000 | 4 | `level_bolts` |
| 4001 | 4 | `level_hero_hit_counts` |
| 4002 | 4 | `hero_respawn_counts_by_level` |
### Saving

There are two ways:

- The player saves in the pause menu. It takes the time from the console's clock, keeps the places of the level's
  objects and the map, packs a whole save and asks for `CARD_JOB_SAVE`. This sets which of the five saves is in use.
- The game saves by itself with `memcard_Save(0, level)`, for example after a mission, a sale or a change of level: 48
  calls. It packs only the game's part and the part of the level where the hero is, and asks for `CARD_SAVE_GAME`, which
  writes them over the old ones. It does nothing when no save is in use yet, or while the card is at work. The second
  argument, when it is not -1, is the level that the save should start in.

The card is written in place: first the game's part, then the level's. If the card is taken out in between, the save
has a new first part and an old second one.

### A new game

The disc has one file with the icons and a complete save of a new game (`disc_table.memcard_data`).
`CARD_CREATE_SAVE` writes it five times, and `memcard_restore_new_game` restores it to start a new game: it
keeps only the volumes and the mono or stereo setting of the player.

## See also

- [sound_driver.md](sound_driver.md): how music and reads share the drive.
- [movie.md](movie.md): how movies are read.
