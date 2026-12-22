# System: start, main loop, flight, loading, memory card, controller

The files of `src/game/system/`, and the two loops that drive everything else.

Tags: what has no tag is what the matched C does. (assumed) has no proof. Nothing was watched in the running game.

| File | What it holds |
|---|---|
| `initonce.c` | `InitOnce`: hardware, IOP drivers, video mode, language; `InitMemSlots`: how the memory is divided |
| `init.c` | `LoadIRXModule`: one driver for the IOP |
| `bmain.c` | `startlevel`: from power-on to the first flight; the films of the title screen |
| `bloaders.c` | the debug font |
| `space.c` | the ship, the flight between levels, the texts of the story, `DoSpaceTransition` |
| `loaders.c` | makes files ready for use; the load of a level in steps |
| `memcard.c` | the memory card |
| `pad.c` | the controller |
| `stash.c` | the store for packed data in the memory of the IOP |
| `update.c` | a box of the level on the screen; the shopkeeper robot |
| `stub.c` | functions that are empty here |

The code that runs while the hero is in a level is not here. It is in the program of the level: the main loop is
`run_level_main_loop` in `src/overlays/shared/level_runtime_and_menus.c`.

## From one program to the next

`main` (`src/core/startup/boot.c`) is a loop over programs:

1. It runs `startlevel`, once.
2. `ParseBin` copies the program of the level that was loaded over the old one, and returns where it starts.
3. That program runs until the hero leaves the level. Then it is step 2 again.

`src/game/` is the program of step 1. A level's program has its own copy of most of it, built from the same source;
the functions that only levels have are in `src/overlays/`. Where this program has nothing to do and a level has, it
calls an empty function of `stub.c`.

## startlevel

1. `InitOnce` ([step by step](disc_and_memory_card.md#start)): resets the IOP and loads its nine drivers, finds out if the disc is for 50 or 60 Hz, sets the video
   mode, starts the memory card, the sound and the controllers, and takes the language of the PS2.
2. Clears the variables of the program.
3. `check_memory_card_at_start`. With no card, or no room for a save, a picture says so, for 11 frames at least, until the card
   is right or a button is pressed.
4. Plays the intro film.
5. Shows a picture and loads the sounds of the menus.
6. `transition_do_transition` (`ui/transition.c`) is the title screen: a flight through space behind the menu. It ends
   when a level is chosen. After 25 seconds without the menu it plays one of three films (`play_title_movie`).
7. `DoSpaceTransition` flies to that level.

## A frame in a level

`run_level_main_loop` does this for each frame:

1. Sends the draw list that the last frame made to the GS, and begins a new one. So the picture is one frame late.
2. Blurs the picture (`AA_BlurPass`) and switches the picture buffers.
3. Updates and draws, by `level_game_mode`, which is `g_game_mode` in the start program. The table with what each mode
   calls is in [gameplay.md](gameplay.md#game-modes).
4. One step for the memory card and its menu.
5. Waits for the drawing. When the frame took longer than the picture lasts, in play or in a scene, it updates once
   more without a new picture, so that the game keeps its speed.
6. When the hero died, also by a fall out of the level, sets the level up again.

How the game counts time at 50 and 60 Hz is in [gameplay.md](gameplay.md#frames-and-time).

## Memory

`InitMemSlots` divides what is behind the program. The struct is `LevelMemory`.

| Part | Size |
|---|---|
| `draw_lists[0]`, `draw_lists[1]` | `current_vu_chain` each: 0x160000 at the start; a level sets its own |
| `hud` | 0x64000, given out by `Hud_HeapAlloc` ([ui.md](ui.md)) |
| `class_buffers` | 0x30000: two classes that the menus and the vendor show |
| `assets` | the file of the level, and behind it the mobys, their vars and the particles |
| the end, from 0x1FF8000 down | what comes from the disc, still packed |

The `debug` places at 0x7000000 are past the 32 MB of a PS2 that was sold. Nothing here uses them.

**The stash** (`stash.c`) is memory of the IOP. It keeps data that is not needed now, still packed: banks 0, 2, 3 and
4 of the HUD, maps, animations. It has 64 blocks at most, and no block can be given back; `init_stash` forgets all of
them at the start of each level.

## Files on the disc

Files have no names. `disc_table` (`DiscTable`, `include/structs/disc.h`) says at which sector each file is and how
many sectors it has; it is itself read at a fixed place. Each file with speech or text comes once per language, and
films come twice, for 50 and 60 Hz. The content is in [assets.md](assets.md).

Files hold offsets where the game needs addresses. The functions of `loaders.c` add the start of the file to each:

| Function | For |
|---|---|
| `prepare_resident_class_render_data`, `register_moby_class` | a class of mobys: parts, joints, animations, sounds |
| `register_object_render_class` | a class of ties |
| `register_shrub_render_class` | a class of shrubs |
| `initialize_tfrag_render_data` | the ground |
| `relocate_sky_definition` | the sky |
| `ParseParticleTexs`, `unpack_effect_texture_rows` | textures of particles and effects |
| `update_world_object_animation` | 96 frames of a scene |

A texture in a file is a number and a few settings. The loader writes the GS registers (TEX0, TEX1, CLAMP, MIPTBP1)
into the same place, and VU1 later sends them as they are. That is why the same struct has two meanings, before and
after.

### Loading a level

Three files make a level. The fields of `DiscTable` have names that do not fit two of them:

| File | Field | What is in it |
|---|---|---|
| core | `shared_archive` | the program, the bank of sounds, the HUD, textures, classes, collision, sky (`CommonArchive`) |
| ship | `level_archives[1]` to `[3]` | the ship that the hero has now |
| gameplay | `gameplay_archive`, at 50 Hz `gameplay_archive_alt` | what stands in the level: mobys, ties, shrubs, paths, boxes, lights, help texts |

**During the flight** `service_level_archive_load` is called once a frame and never waits. Its steps (`enum
LevelLoadStage`): read the core file, the ship and the gameplay file to the end of the memory; stop the old sounds,
free them, link the rest, send the new sounds to the IOP, wait for them. The drive reads at full speed; after an
error, or 720 frames with no answer, it goes slower and the last file is read again.

**In the program of the level** `start_level_from_files(full, keep)`
(`src/overlays/shared/level_gameplay_loading.c`) makes the files ready. When the hero dies it runs again with `full` 0:
then only the gameplay file is read and used again.

1. The pictures of the HUD.
2. The index of the core file (`LevelIndex`, `include/structs/level_file.h`): it says where everything is. It is kept in
   the first draw list, which is free while the level loads.
3. The textures that stay in the memory of the GS are sent there, and the rest of the file is unpacked to
   `LevelMemory.assets`.
4. Ground, occlusion, sky and collision; then the classes of mobys, ties and shrubs, textures of effects and particles,
   the textured spheres and the height map.
5. The sounds: a definition has only a place in a list, and gets its number in the bank here.
6. The ship: two classes with their textures.
7. The gameplay file (below).
8. A report of the memory for the developers. `STUB_printf` prints nothing in the game that was sold.
9. With `keep` the hero, light, sound and music go back to the last checkpoint. Without it the counts of deaths in each
   mission and all that was noted about mobys is cleared.

**The gameplay file** is packed and starts with a list of offsets (`GameplayFile`). `load_level_gameplay` goes through
it part by part. Each part is copied behind the one before, on a multiple of 64 bytes.

| Part | What becomes of it |
|---|---|
| settings | background, fog, the height below which the hero dies, the place of the ship and its path |
| lights | up to 12 directional lights, and zones (balls) in which mobys get other light |
| help texts | of one language |
| ties, shrubs | matrix, ball around it, light. They are sorted by class |
| cameras, sound boxes | with their variables |
| mobys | see below |
| variables | each moby, camera and sound box gets a copy of its own. Then links are set: numbers of mobys, places in the same variables, places in data that several share |
| groups | lists of mobys; those that are not there are taken out |
| paths, rails, cuboids, spheres, cylinders, clip volumes | |
| grids | 64 x 64 cells of 16 units: what stops the camera, and the zones of light |
| occlusion | for each piece of ground, tie and moby the bit that says if it can be seen |

At the end come the ship, the hero, and the cameras.

**Which mobys are there** (`enum MobySpawnFlags`). A moby without flags always is. Else it is not there when it was
gone at the last checkpoint, or:

| Flag | It is there |
|---|---|
| `MOBY_SPAWN_UNTIL_MISSION` | until its mission is done. If it was ever killed on this level it has half its bolts |
| `MOBY_SPAWN_AFTER_MISSION` | when its mission is done, with a number of bolts of its own; half of them if it was killed since the hero came to the level |
| `MOBY_SPAWN_ONCE_A_VISIT` | until it is killed, and again when the hero comes back to the level |
| `MOBY_SPAWN_UNTIL_KILLED` | until it is killed, for the whole game |

When a moby has several flags, the first two decide and the last two are not looked at. With `MOBY_SPAWN_BOLT_SOURCE` the save also counts how many bolts came out of it.

Bugs of the game: the debug list of class sizes gets the offset of the list as its length, and of each clip volume 144
bytes are copied though the next one starts after 128.

## The flight (space.c)

`DoSpaceTransition` takes the hero to `space_load_level`.

1. It picks the ship: the third one from Oltanis on, the second from Batalia on, else the first. "From" means that the
   level is open or is where the hero goes.
2. It stops all sound.
3. The story. Texts on black (`show_story_slides`) and films are shown the first time:

   | When | Texts | Films |
   |---|---|---|
   | to Veldin, new game | 0 to 4 | 0, 1, 2 |
   | from Veldin to Novalis | 5 to 8 | 3, 4, 5 |
   | to Eudora | 9, 10 | 6 |
   | leaving Umbris, with Batalia open | 11 | 7 |
   | to Gemlik | 12, 13 | 8 |
   | leaving Oltanis, with Quartu open | 14 | 9 |
   | to Kalebo III | 15, 16 | 10 |

   For the first two the level loads while the last text shows, and there is no flight.
4. The level that the hero leaves counts as finished (`level_visit_state`), but not Umbris and Oltanis while the next
   level of the story is still closed.
5. The flight: `initialize_level_runtime` loads its own small file. Four scenes play in any order, never the same
   twice in a row, until the files of the level are read; then comes the arrival, with the planet and its name.
6. It ends when the level is loaded and the memory card is done.

`level_render_state` (`SpaceFlight`) holds the ship. `update_resident_gameplay_state` runs its stages; the first and
the last play in a level:

| Stage | What happens |
|---|---|
| `SPACE_FLIGHT_BOARDS` | the hero gets in; then the menu with the levels opens |
| `SPACE_FLIGHT_LEAVES` | the ship flies off along a path of the level. It turns to the first point for 2 seconds, then gets faster |
| `SPACE_FLIGHT_IN_SPACE` | the flight |
| `SPACE_FLIGHT_LANDS` | the scene in which the hero gets out |

Triangle, Circle or Cross skips the scenes.

In a level `src/overlays/shared/ship_mode_and_level_entry.c` starts these stages. There are ten scenes with the ship:
getting in and getting out for each of the three ships, and four more, for Orxon with the red ship before the hero has
the O2 Mask (Clank goes alone) and for Oltanis with the purple ship. A level begins with the landing, but not the
first Veldin, Novalis before Kerwan is open, and Oltanis before its first scene was shown. When the player picks the
level where the hero already is, the scene of the landing starts late, just before the hero gets out.

`update_hero_ship` (`sound_playback.c`) is the ship that stands in the level: near its door it asks for
Triangle. On Orxon it first plays what Clank found.

A scene comes in parts of 96 frames (80 in a level at 50 Hz). `parse_space_scene_chunk` unpacks the next part when one
is over. Each part has the camera for each frame, and for each actor a place and a pose for every second frame; the
frames between are blended.

Bug of the game: when a scene ends, the O2 Mask is deleted once for each actor, not once.

## The memory card (memcard.c)

`memcard_update_state` runs one step per frame. The jobs, the format of a save and the two ways of saving are in
[disc_and_memory_card.md](disc_and_memory_card.md#memory-card); what the player sees is in [ui.md](ui.md#the-memory-card).

## The controller (pad.c)

The fields and bits are in [data-structures.md](data-structures.md#padstate-includestructspadh).

`UpdatePad` fills `g_controller_state` (`PadState`, `include/structs/pad.h`) once a frame, from the first port only.

- `held`, `pressed` and `released` are the buttons, with the left stick as directions too. `raw_...` leaves the stick
  out. With mirrored levels left and right change places; `..._unmasked` does not have that, for the menus.
- Sticks go from -1 to 1. The middle 48 of 127 count as 0.
- `PAD_STICK_FLICK` is a quick move of the left stick: from the middle to the edge within 4 frames, or a turn of 55
  degrees within 5.
- `mode` hides buttons for one frame: 1 takes away up, down, Triangle, Circle and the right stick, 2 leaves only Start
  and Select.
- A button that is held repeats when `rep_rate` is set.
- The buttons tell how hard they are pressed (`analog[4]` and on).
- The motors never run. Their levels are set to 0 and nothing sends them; the PS2 library function for it is not even
  in the program (`src/core/input/vib_profile.c`).
