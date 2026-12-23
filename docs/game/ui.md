# Menus, HUD, map, vendor and help

What the player sees that is not the level itself. The code is in `src/game/ui/`:

| File | What it holds |
|---|---|
| `transition.c` | the title screen |
| `pause.c` | the menu: pages, screens and what each screen does; also new game, challenge mode and shadow volumes |
| `menu.c` | which part of a map the hero uncovers, and the memory card menu |
| `map.c` | the map screen: the maps in memory, zoom, and drawing |
| `hud.c` | the HUD elements, their pictures, and flat drawing for everyone |
| `help.c` | the help desk window, the texts by id, and the galaxy map |
| `vendor.c` | the screens on the vendor; also the height of water |

These files are part of the start program and of every level (see
[architecture.md](architecture.md#2-level-overlays)). Code that only a level needs is in `src/overlays/shared/`:

| File | What it holds |
|---|---|
| `pause_menu.c` | the menu of a level, the codes, and the checkpoint |
| `map_menu_filters.c` | the level copies of `menu.c`: map filters and the memory card menu |
| `level_runtime_and_menus.c` | the main loop of a level, and the map: reading and uncovering it |
| `weapon_hud_and_counters.c` | the HUD elements, the weapon ring and the ring of Gadgebot commands |
| `numeric_hud_sprites.c`, `segmented_hud_meter.c` | the HUD of the hoverboard races; the health bar of a boss |
| `vendor_menu.c`, `vendor_screen_drawing.c`, `vendor_screen_init.c` | the vendor; the last one is the scene of a person who gives an item |
| `npc_dialog_and_pad_history.c` | the talks with characters, and which buttons were pressed lately |
| `debug_menu_and_text.c` | the debug menu, debug texts, and the texts of the slideshow |

Everything below comes from the matched C. (assumed) marks what it does not prove. Times are frames at 60 per second.

## The title screen

`startlevel` calls `transition_do_transition` once after start-up. It stays there until the player starts a game.

1. `transition_load_wad` loads the title file: textures, object classes, a small level, a flight scene, the logo, and
   the help texts of eight language groups. `initialize_level_render_state` sets up the fog, lights, ties and shrubs
   of the small level and makes room for 64 mobys.
2. It loads the files that stay in memory from now on (`level_root`, six of them; the HUD is one).
3. The logos stay for at least 180 frames.
4. Each frame: `update_gameplay_frame` moves the flight and its actors, `Transition_DefaultDraw` draws. The logo fades
   in after 30 frames, the text to press Start comes after 120 and gets stronger and weaker. Start or Cross opens the
   menu (`open_title_menu`).
5. `transition_sound_cues` lists the sounds of the flight: from which frame to which.
6. After 1500 frames (25 seconds) without the menu it plays a film with `play_title_movie`, films 1, 2 and 3 in turn, and
   begins the flight again.

The flight is one of the scenes of `space.c`; see [system.md](system.md).

## The menu

The menu is not drawn flat. It is 14 mobys, the panels, that hang in front of the camera, and each panel shows a
texture. Two builds of the outer loop exist: `update_title_menu` and `draw_title_menu_pages`
(`pause.c`) for the title screen, `update_pause_menu` and `draw_pause_menu_pages` (`pause_menu.c`) in a level. The
screens are the same code in both.

| Record | What it is |
|---|---|
| `MenuSystem` (`menu_system`) | the open menu: state, page now and next, what comes after closing, buffers |
| `MenuPage` | an animation for each panel, a screen for each panel, the page to go back to, and which screen has the focus |
| `MenuScreen` | `enter`, `update`, `draw`, `leave`, its area, and data of its own kind (lists, grids, labels, pictures, ...) |

All three are in `include/structs/menu.h`.

### Opening and closing

- In a level Start opens the menu (`open_pause_menu(MENU_OPEN)`), Select or R3 the map (`MENU_OPEN_MAP`). Not in the
  first frames of a level, not while the memory card works, not without health, and not in a ride: there Start opens a
  question instead (see [gameplay.md](gameplay.md#messages-that-stop-the-game)).
- `open_pause_menu` stops the sound and the music and sets the game mode to `GAME_MODE_MENU`. The first update then
  sets the menu up. The draw lists of the level give most of their memory to the menu.
- A screen closes the menu by returning something other than 0 from `update`. `close_request` says what comes next:
  back to the game, travel, a film, a scene or a slide show. After a film the menu opens again where it was
  (`return_page`).
- For the first 10 updates the menu cannot close.

### Changing the page

A screen sets `menu_system.next`. The next update calls `leave` on all old screens and starts the animation of the
panels: forward, or backward when the player goes back. After 12 updates the new page is current, and its screens get
`enter`. Triangle goes to `MenuPage.back`; Start, Select or R3 closes (`Pause_PageInput`).

The focus is on one screen of the page. It moves when a list or grid ends at the top, the bottom or a side
(`pending_focus`).

### Drawing

A screen draws into a texture that is just big enough, and that texture goes on its panel. What `draw` returns says
which part of it (`enum MenuDrawResult`). Returning `MENU_DRAW_NOTHING` leaves the panel empty for this frame. Screens
with `MENU_SCREEN_DRAWS_DIRECTLY` skip the texture.

### Kinds of screens

| Data | Functions | Used for |
|---|---|---|
| `MenuTextListData` | `update_menu_entry_actions`, `render_localized_ui_entry_list`, `draw_menu_text_list` | lists of texts; Cross does the `MenuListAction` of the entry |
| `MenuItemGridData` | `update_menu_grid_selection`, `draw_menu_item_grid` | weapons and gadgets; Cross puts the item to use, or takes it off the head or the feet |
| `MenuItemSlotsData` | `update_menu_item_slots`, `draw_menu_item_slots` | the eight places of the quick select |
| `MenuLabelData` | `draw_menu_label` | a text: fixed, or of the chosen entry, item or level; scrolls when it is too high |
| `MenuOptionListData` | `update_menu_option_list`, `DrawCheatsMenu` | things that are on or off: cheats, the video mode |
| `MenuChoiceListData` | `update_menu_choice_list`, `draw_menu_choice_list` | settings with up to four values |
| `MenuStreamData` | `update_menu_resource_stream`, `draw_menu_resource_stream` | pictures from the disc |
| `MenuItemPreviewData` | `update_item_preview_binding` and near it | the item that turns round |
| `MenuPreviewSceneData` | `LoadHandGadget`, `HelperMobyMenu_Init` | Ratchet with his gear; the helper who talks to the player |
| `MenuMissionListData` | `update_menu_mission_list`, `MissionMenu_DrawObjectives` | the missions of a planet |
| `MenuSaveSlotData` | `saving_data_menu`, `loading_data_menu`, `update_menu_save_at_end`, `draw_save_slot_list` | the five saves |
| `MenuTextBoxData` | `update_menu_credits`, `draw_menu_credits` | the credits |

Some of the function names do not say what the function does. Trust the comment above the function.

### Memory and the disc

The menu cuts five buffers out of the memory of the draw lists: three small ones for pictures and two big ones for
animations (with the map open: one small one). A screen borrows one with `acquire_menu_stream_buffer` and gives it
back in `leave`. Pictures use two buffers: the old picture stays on the screen while the new one is read. The
animations of Ratchet work the same way, with a queue (`queue_preview_animation`).

### Quick facts

- Goodies: a page of its own, only in challenge mode, or once the game was started again in it, or when `goodies_always` is set
  (nothing in the C sets that). The last four entries need enough skill points or all gold weapons
  (`update_goodies_list`).
- Challenge mode: `start_challenge_mode` starts a new game, but keeps weapons, gold weapons, ammo,
  bolts, gold bolts, quick select, vendor stock, skill points, cheats, goodies and health.
- The clock of the save counts in 1/60 of a second (`count_play_time`). At 50 Hz it runs about four percent fast: the
  step that makes up for the missing frames comes every 40 frames and not every 50.
- 50 or 60 Hz: a game whose disc says PAL (`SYSTEM.CNF`) starts at 50 Hz, and the options of the title screen have an
  entry to change to 60 Hz (`title_options_items_with_video`, then `FREEZE_VIDEO_MODE`). The game asks first, tries
  60 Hz and goes back to 50 after ten seconds without an answer. The choice is not in the save (`mc_gamedata`), so each start is at
  50 Hz again. On an NTSC disc the entry is missing.
- Codes: hold exactly L1 and R2 and press 20 buttons (`process_unlock_code_input` in `pause_menu.c`).
- A question with yes and no: Circle is yes, Triangle no. In Japan Cross is yes too.

### The checkpoint

Also in `pause_menu.c`. `set_checkpoint` notes where the hero comes back after they die, with the light, the sound and
the music, and which mobys are gone for good. `restore_or_clear_level_state` puts all of it back when the level starts
again. A moby that gives bolts has a row of its own (`find_or_assign_bolt_source_slot`), so that it can be known how
many it gave.

## The memory card

Two layers:

1. `src/game/system/memcard.c` reads and writes the card, one job at a time. See [system.md](system.md).
2. `menu.c` decides what the player is told. `Menu_RunStateHandler` runs once a frame and calls the handler of the
   step (`mode_freeze_state`, `enum CardMenuState`).

| Step | What happens |
|---|---|
| `CARD_MENU_START`, `_CHECK_CARD` | forgets the last card, waits until the card answers |
| `_UNFORMATTED`, `_ASK_FORMAT`, `_START_FORMAT`, `_FORMATTING` | only when the player wants to save: asks, then formats |
| `_FORMATTED`, `_LOOK_FOR_SAVE`, `_LOOKING` | looks for the save file |
| `_NO_SAVE`, `_ASK_CREATE`, `_START_CREATE`, `_CREATING` | asks to make a save file; `_FULL` when there is less than 350 KB |
| `_HAS_SAVE` | waits until the player has saved or loaded once |
| `_READY` | all is well; goes on from here to `_AUTO_SAVING` or `_REMOVED` |
| `_FORMAT_FAILED`, `_CREATE_FAILED`, `_LOAD_FAILED`, `_SAVE_FAILED` | shows the message, then starts again |
| `_BEGIN_UNFORMATTED`, `_BEGIN_NO_SAVE` | the same questions at the start of the game: play on without saving |

The wishes and answers of the player come in through `mode_freeze_flags` (`enum CardMenuFlags`). The message itself is
a freeze screen: `mode_freeze_init(FREEZE_CARD, ...)`.

There are five saves in the file. The list of saves is a normal menu screen (`draw_save_slot_list`). After a load the
menu sets the sound as the save says and loads the level of the save. The game saves by itself once `save_requests` is
on, which happens after the first load or save.

## The map

A map is 512 x 512 points, one byte each, drawn from above. The file has two pictures of it: the real map and how it
looks where the hero has not been. A third part, the mask, gives each point a kind from 0 to 15.

Uncovering:

- `MapState.hidden` has one bit for each point. `reveal_map_around_position` (level code) clears the bits in a circle
  of 16 points around the hero, but only for points of a kind that is allowed now. Kind 0 always is. For the others
  `MapFilter` says when: by height, in water or not, on a rail, on magnet boots, or by a function of the level.
- Those functions are the `map_filter_lNN_K` in `menu.c` (`ovl_map_filter_lNN_K` in a level): level NN, function K. They
  exist because floors of a level lie over each other on the map.
- The last row and column of the 512 are never uncovered: the loops stop one too early.
- The bits of a level go into 2048 bytes of the save (`save_map_coverage`): packed run lengths, or when that does not
  fit, one bit for each 4 x 4 points.

The map screen (`DrawMapScreen`):

- There are five slots for packed maps, of which a level uses three at most. The chosen level is unpacked, and
  `compose_bitmap_from_mask` mixes the two pictures. While the disc is idle the neighbours in the list are read too: 1
  after, 1 before, 2 after, up to 3 before.
- With the Map-O-Matic it reads other files, with the secret places. In memory these maps have `MAP_WITH_SECRETS`
  (256) added to their number.
- The right stick up and down zooms from 0.65 to 4, the left stick moves.
- `update_map_icons` (`gameplay/missionfunc.c`) places the icons: at a moby in this level, at a kept place in another.
  An icon shows when its mission is open.
- `draw_map_overlay` draws it all, and pushes icons apart that lie over each other.

The galaxy map with the planets is another thing: `draw_level_selection_map` in `help.c`.

## The HUD

13 elements, each a `HudElement` (`include/structs/hud.h`). An element does not know what it is; it has an icon, a
pointer to a number, and three functions.

- `show_hud_element(element, icon, init, update, draw, value, max)` puts something in an element. The same content
  again changes nothing. New content waits in the `next_` fields until the old one has slid out, or goes in at once
  when both have `HUD_SWAP_AT_ONCE`. It returns an id, which the caller needs for `hud_keep_visible` and
  `remove_hud_item`.
- With the vendor open only `HUD_SLOT_BOLTS` and `HUD_SLOT_AMMO` take new content.
- `timer` lets an element slide out again. L3 shows health and bolts for 180 frames.
- What there is to show (counters, air, Morph-o-Ray, Suck Cannon, the weapon ring, health) is in
  `weapon_hud_and_counters.c`.

### Rings, races and bosses

- The weapon ring: Triangle held opens it, the left stick or the arrows choose one of eight places, and letting go
  takes the item. The ring of Gadgebot commands works the same way with four places.
- In a hoverboard race the element in the middle counts the turns and poses of a jump (`TrickHudState`). After the
  landing it shows the name of the combo and its points. The panel at the bottom has the lap and the place.
- A boss has a bar of 3, 6 or 7 segments (`draw_hud_segment_meter`).

A message at the bottom that is not an element: `hud_msg_text1`, drawn by `update_hud` with a fade of 8 frames.

### HUD pictures

An icon is a row of `hud_icon_table`: an id and a number of frames. `GetIconFrame(icon, n)` gives the picture, and
`get_frame_tex` its TEX0 value. The first use of a picture in a frame finds a place for it in GS memory and queues the
upload.

The pictures come in banks (up to eight in the file). In play bank 0 sits in GS memory, in the 8 bits that the depth
buffer leaves free, and bank 1 in main memory. The others are kept packed in the stash and are unpacked when they are
needed: the menu takes 0, 2 and 3, the map 0, 2 and 4 (`unpack_hud_banks`).

Drawing functions take pixels, or 16ths of a pixel for the ones named `subpixel`, `uv` and `rect`. `draw_hud_line`
draws a line, not a rectangle; `append_screen_rect_packet` draws the rectangle.

## Help desk

`HelpState` (`g_help_state`, `help_popup_state` in a level) is one window at the bottom of the screen.

- A level asks for a message by writing its id to `pending`. `Help_Update` takes it when the window is closed.
- No help until 120 frames after the player first pressed a direction.
- The window opens with the Triangle button in it and waits for the voice, grows to the size of the text, and stays
  for 420 frames or until the voice has ended. Triangle closes it in every state.
- The voice is stream 30000 plus the number in the message ([audio.md](audio.md)). Text and voice can be turned off
  one by one.
- `help_records` counts how often and how late each message was shown, and in which levels. The last messages are kept
  for the menu (`push_help_history`).

`help_msgs` holds all texts of the game in the chosen language, not only help. `msg_string(id)` gives any of them.
The names of the ids are in [text_id.h](../../include/enums/text_id.h). To read the texts themselves, take them from your
own disc: `python3 tools/extract/extract.py texts baserom/SCES_509.16.iso assets/texts`.

## Talks with characters

A moby with something to say calls `Npc_TryStartDialog` in each frame. A talk is a list of steps (`DialogStep`): a help
text, a scene or a movie, what the hero must have for it (bolts, an item, gold bolts), and which step comes then. The
text shows while the hero is near and the two look at each other, and Triangle starts the scene. In the US and in PAL
v1.00 it is enough to be near for the text. How far a talk is, is kept in `global_map_points`, together with the
places of missions.

## The debug menu

`update_debug_menu` and `draw_debug_menu` are in every level, as game mode -1, but no code is known that opens it
([datamining.md](datamining.md#2-the-i-5-debug-menu-game-mode--1)). It has six columns: what runs, modes (free camera,
profiler, invincible, scene to play), what is drawn, ammo, fog, and a last one that writes places to files on the PC of
a developer. `DebugMenu` in `include/structs/debug_menu.h` is its state. The free camera is `update_debug_camera`.

## Vendor

What it sells is a list of rows (`VendorRow`): the stock of this vendor, then ammo for every other weapon the player
has. With the PDA it is only ammo, at a higher price. The Persuader lowers prices.

`update_vendor_menu` (level code) goes through `enum VendorStep`: opening, open, closing, or the scene in which
Ratchet gets the new item. `draw_vendor_screen` draws the vendor in front of a copy of the screen, not the level.

The body of the vendor has six screens. `draw_vendor_screens` draws each into a texture and puts it at
the place that three joints of the vendor give:

| Screen | Function | Shows |
|---|---|---|
| 0 | `update_scrolling_status_message` | one of 24 texts at random, in dot letters |
| 1 | `render_vendor_item_details_pass` | the item, its name and price |
| 2 | `draw_vendor_shopkeeper` | the shopkeeper |
| 3 | `render_vendor_buy_label_pass` | what Cross does now |
| 4 | `draw_vendor_exit_label` | what Triangle does now |
| 5 | `render_vendor_item_icon_strip_pass` | the row of icons; from eight items on it scrolls |

All get noise and a bright band that moves down, like an old monitor.

A purchase is a small state machine of its own (`VendorBuyStep`): the panel folds out, asks, folds away, and then the
player pays. Cross buys; in Japan Circle does too. PAL v1.00 also remembers the buttons of the frame before and takes
only new ones.

`vendor_screen_init.c` uses the same scene for a person who hands an item to Ratchet, as on Novalis.
