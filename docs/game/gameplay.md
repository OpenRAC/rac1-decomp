# Gameplay: modes, time, missions, messages

What holds the game together between the level, the hero and the menus. The code is in `src/game/gameplay/`:

| File | What it holds |
|---|---|
| `camera.c` | the cameras; see [camera.md](camera.md) |
| `freeze.c` | messages and questions that stop the game |
| `missionfunc.c` | the missions of a planet, and the icons on the map |
| `actuator.c` | vibration of the controller (not used), and giving texture memory back |

The hero is level code ([architecture.md](architecture.md#the-hero-and-the-pad)), and so are most objects
([mobys.md](mobys.md)). Everything below comes from the matched C; (assumed) marks what it does not prove.

## Game modes

One number says what the game does now: `g_game_mode` in the executable, `level_game_mode` in a level (`enum GameMode`,
`include/enums/game_mode.h`). The main loop of a level, `run_level_main_loop` in
`src/overlays/shared/level_runtime_and_menus.c`, looks at it once a frame and calls an update and a draw function:

| Mode | Update | Draw |
|---|---|---|
| `GAME_MODE_DEBUG_MENU` (-1) | `update_debug_menu` | `draw_debug_menu` |
| `GAME_MODE_PLAY` (0) | `update_play_frame` | `draw_play_frame` |
| `GAME_MODE_MOVIE` (1) | `play_queued_movie` | |
| `GAME_MODE_CUTSCENE` (2) | `update_cutscene_playback` | `draw_frame_without_hud` |
| `GAME_MODE_MENU` (3) | `update_pause_menu` | `draw_pause_menu_mode` |
| `GAME_MODE_MESSAGE` (4) | `update_mode_freeze` | `draw_message_frame` |
| `GAME_MODE_VENDOR` (5) | `update_vendor_menu` | `draw_vendor_screen` |
| `GAME_MODE_SPACE` (6) | `update_resident_gameplay_state` | `dispatch_game_state_update` |
| `GAME_MODE_SLIDESHOW` (7) | `update_slideshow` | `draw_framebuffer_with_timed_text` |

What the loop does around it is in [system.md](system.md#a-frame-in-a-level). A level starts in `GAME_MODE_SPACE`, as
the flight to it is still on the screen.

### A frame of play

`update_play_frame` is the frame of the game itself, although the name only tells the first part of it:

1. Start, Select or R3: opens the menu, the map or a question, and stops here.
2. Shows the health and the bolts when L3 is pressed.
3. The mobys (`update_visible_resident_objects`), and the sound boxes of the level.
4. The hero (`coordinate_hero_frame_update`).
5. The particles.
6. The camera (`Camera_UpdateFrame`), or the debug camera.
7. The sound, the point lights, the shadows, the HUD, the help window.

Before step 1 come messages of the memory card. The US version and PAL v1.00 do not wait while the card is busy or the
Visibomb flies.

The order matters: a moby sees the hero where they were a frame ago, and the camera sees both as they are now.

### Cutscenes

`start_scene(scene)` starts a scene of the level (`src/overlays/shared/cutscene_and_movie_playback.c`,
`CutsceneState`). It hides the hero, the moby that asked for it, mines and decoys, and waits until the speech is
loaded. The scene comes from the disc in parts of 96 frames (80 at 50 Hz), packed: one part plays while the next is
read. A part has the camera of each frame, and a place and a pose for each actor in every second one. The level goes
on around it.

Start ends a scene when the player may skip it: in challenge mode, on the first Veldin, and after the first time through the
game. `finish_cutscene` deletes the actors, shows the hero again, at another place when the scene says so, and goes on
with the talk that started it.

### Movies and the slideshow

`prepare_movie_playback` does not play a movie, it asks for one: it stops the sounds, and puts the textures away in
the memory of the GS to have room. The main loop then plays it with `play_queued_movie`, and `movie_exit_to_gameplay`
brings the textures back. There are three lists: movies of the story, a few without a language, and those of the
flights.

The slideshow shows still pictures, each for its time, with the next one read meanwhile. Slides 9 to 17 are only for the
American version, 18 to 27 only for the others; at the end 40
and 41 are for the others, 42 to 45 American.

## Frames and time

The game counts in frames, and a frame is 1/60 or 1/50 of a second. `set_video_timing` (`mobyutil.c`) sets the numbers
that make up for it:

| Global | 60 Hz | 50 Hz | For |
|---|---|---|---|
| `frame_scale` | 1 | 1.2 | speeds given for each frame at 60 |
| `g_frame_scale_sq` | 1 | 1.44 | accelerations given that way |
| `inv_frame_scale` | 1 | 1 / 1.2 | numbers of frames |
| `g_frame_time` | 1/60 | 1/50 | speeds given for each second |
| `g_frame_time_sq`, `g_frame_time_cube` | | | accelerations for each second, and once more |
| `frame_scale_fifths` | 5 | 6 | the same as `frame_scale`, in whole numbers |

The helpers are in `src/game/math/fastfunc.c`:

| Function | Gives | Use it for |
|---|---|---|
| `scale_by_frame_scale(x)`, `scale_by_frame_time(x)` | x for this frame | speeds |
| `scale_game_frame_count(n)` | n at 60 Hz, n / 1.2 at 50 | a time in frames that should last the same |
| `scale_ticks(n)` in `src/game/` | n at 60 Hz, 1.2 x n at 50 | turning a number of frames that have passed into 1/60 seconds |
| `scale_ticks(n)` in a level | n at 60 Hz, n / 1.2 at 50 | a time in ticks, as `scale_game_frame_count` |
| `fast_dec_timer(&t)`, `FastDecTimer(&t)` | 0 while it runs, 2 in the frame it ends, 1 after that | timers of 32 and 16 bits |

`scale_ticks` is two functions with one name. A level has its own copies of these helpers, which differ only in the
number they read, and this project gives functions with the same instructions one name. All level code calls the copy
that reads `inv_frame_scale`: `scale_ticks(60)` is 50 frames at 50 Hz, one second. In the main program the function of
that name reads `frame_scale`. In the same way `scale_by_frame_scale_sq` in a level is x * `inv_frame_scale`; the level
files call it `scale_frames`.

## Missions

Each planet has a list of missions (`mission_lists_by_level`), and an id of 0 ends it. A mission is data, not state:

- `known_if` and `known_arg`: when the player knows of it. `done_if` and `done_arg`: when it is done. Both are a
  `MissionCondition`: a level is open, an item is there, a point of the map is done, a gold bolt was found, or a
  function says so. Those functions are in `src/game/gameplay/missionfunc.c`, with copies for the levels in
  `src/overlays/shared/mission_conditions.c`.
- `get_step`: a function that gives the step the player is at, and `texts` has a line for each step.
- Flags: gone from the list once done, never in the list, or not known before the first visit.

`update_mission_list` works out the status of all of them for the planet on the map. The menu and the map read that.
`collect_mission_ids` makes the list that is shown.

The points of the map (`global_map_points`) are what most missions look at: 0 nothing yet, 1 changed, 2 and more
done. The level writes them, the save keeps them.

The icons on the map belong to a mission or are always there. `update_map_icons` places them: eight have fixed places,
the others stand at a moby of this level, or where that moby last was in a level that the player has left
(`copy_level_object_positions`).

## Messages that stop the game

`mode_freeze_init(reason, page, auto_save)` stops the sound, keeps the mode it came from, and opens the message (`enum
FreezeReason`). `update_mode_freeze` counts the timers and reads the buttons, `draw_freeze_message_box` draws.

| Reason | When | Buttons |
|---|---|---|
| `FREEZE_RACE` | a hoverboard race: Start, or its end | Cross leaves it, Circle or Start goes on |
| `FREEZE_LEAVE_FLIGHT` | Start in a ship | Triangle leaves, Cross goes on |
| `FREEZE_LEAVE_GIANT_CLANK` | Start as Giant Clank on Quartu | Triangle leaves, Cross goes on |
| `FREEZE_TITLE_ONLY` | nothing in the C opens it | Cross goes on |
| `FREEZE_SAVE_ICON` | once, before the first automatic save | Cross, after two seconds |
| `FREEZE_VIDEO_MODE` | the player turns 60 Hz on | tries it, then goes back after 600 frames without an answer |
| `FREEZE_CARD` | the memory card needs an answer | depends on `mode_freeze_state`; see [ui.md](ui.md#the-memory-card) |
| `FREEZE_CARD_REMOVED`, `FREEZE_SAVE_FAILED` | at the save before challenge mode: the player goes on without a save, or the save went wrong | Cross starts challenge mode without a save |

A button only works after a short wait, so that the press that opened the message does not close it too.

## Vibration

Eight waves (`ActuatorWave`) can run at once. Each has a shape (rectangle, triangle, two ramps, cosine), a delay and a
length, belongs to one of the two motors, and adds to the others or scales them. `actuator_CalcPower` mixes them.
Nothing in the C calls it, and `pad.c` clears the two strengths at every poll and sends nothing.
