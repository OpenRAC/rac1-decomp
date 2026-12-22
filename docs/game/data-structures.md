# Data structures

Vectors, `Moby`/`MobyClass`, the hero, the pad, and the main globals. Moby behaviour is on [mobys.md](mobys.md). A
port must keep these layouts exactly.

The headers are the reference: every field and its offset is there, with a comment, and most offsets are checked at
compile time. This page says which record is where, and what a list of fields does not say.

## Vectors (`include/structs/vector.h`)

| Type | Size / align | Layout | Use |
|---|---|---|---|
| `Vec4f` | 16 / 4 | `f32 x, y, z, w` | A float vector embedded in records whose alignment is only 4. `Moby.pos`, `Moby.rot` and `Moby.bsphere` use it. |
| `Vec4A` | 16 / 16 | `f32 x, y, z, w`, `aligned(16)` | The same four floats, aligned so that one `lq`/`sq` moves them. |
| `VecQuad` | 16 / 16 | `u32 __attribute__((mode(TI)))`, a 128-bit integer | The raw quadword. It isn't called `u128` because source files declare their own `u128`. |
| `Vec4` | 16 / 16 | `union { VecQuad q; f32 f[4]; s32 i[4]; }` | The general 16-byte vector: copy it as one quadword (`.q`), read it as floats (`.f`), or zero/test it as ints (`.i`). The hero and its sub-records use it everywhere. |

Alignment:

- `lq`/`sq` (and `qcopy`/`qzero`) ignore the low four address bits. A misaligned `Vec4` does not fault; the access
  silently rounds down to the containing quadword.
- A port must keep `Vec4`/`Vec4A` 16-aligned and 16 bytes long. A 4-aligned `struct {float x,y,z,w;}` is only right
  where retail used `Vec4f`.
- `Vec4f` vs `Vec4` changes codegen (struct padding, whether gcc uses `lq`), so both exist.

## Moby (`include/structs/moby.h`)

One 0x100-byte record per live object. Lifecycle: [mobys.md](mobys.md). Some fields that say more than their name:

- `state`: from 0x80 on the moby is gone; see [States](mobys.md#states).
- `rot.z` is the yaw. `rot_row0` to `rot_row2` are the axes made from `rot`.
- `frame`, `next_frame`, `seq`, `next_seq`, `anim_time`: the pose shown lies between two frames, which may be of two
  sequences.
- `save_id` and `mission`: see [mobys.md](mobys.md#save-id-mission-and-the-collectedkilled-tables).
- `parent` is the moby that made it, but some classes keep something else there.
- `lod_dist` and `metal_dist` are distances in world units: from the first on, the simple model is drawn; nearer than
  the second, the parts of the model that shine like metal are drawn too (`func_00212658`, handwritten).
- `pose_key` starts as `index << 16`. `refresh_moby_spatial_bounds` adds 1 to the low half, so that the collision code
  (`func_001EFE10`) knows that a shape it unpacked before is out of date.
- `bounds_frame` is the frame of the animation whose sphere is in `frame_bsphere`.

### Moby.flags

The names are in `enum MobyFlags`. What sets the main ones:

| Bit | Meaning | Evidence |
|---|---|---|
| 0x0002 | not in the list of mobys to update. Set when the class has no update function, and cleared again if the class's first sequence has 2+ frames | `InitMobyInstance`, `src/game/moby/mobyfunc.c` |
| 0x0004 | skip the post-update pass `refresh_moby_spatial_bounds` | `update_visible_resident_objects` |
| 0x0005 (0x1 and 0x4) | set together when the class has no header (`pclass = 0`) | `InitMobyInstance` (`flags \|= 5`) |
| 0x0008 | `MOBY_SEE_THROUGH`: parts with an alpha of 8 and more are drawn, and not only from 96 on | `moby_proc` |
| 0x0010 | has a glow colour (class +0x40 copied to `glow_color`) | `InitMobyInstance` |
| 0x0040 | skip the per-frame pre-pass `advance_moby_animation`; also set on creation when class byte +0x0C is 1, the first sequence has one frame and its byte +0x11 is negative | `update_visible_resident_objects`, `InitMobyInstance` |
| 0x0200 | `MOBY_BLENDS_ADD`: its colour is added to what is behind it | `moby_proc` |
| 0x0400 | class has a shadow (class byte +0x0F); `shadow_range` set to 0x18 | `InitMobyInstance` |

The class header's `flags` (+0x44) is ORed in on creation.

## MobyClass (`include/structs/moby.h`)

Pointed at by `Moby.pclass`. The sequences come at its end, so it has no fixed size. Only fields that code reads have
a name.

- `callbacks` (+0x2C) = the 6-word table from the level's `vtbl` record, stored by `assign_moby_class_data`
  (`src/game/moby/mobyutil.c`); see [mobys.md](mobys.md#binding-classes-to-update-functions).
- `sound_count`, `lod_dist`, `metal_part_count`, `has_shadow`, `glow_color` and `flags` give a new moby its first values (`InitMobyInstance`).

## Hero (`include/structs/hero.h`)

Ratchet: one 0x2300-byte singleton at **`g_hero`** `hero_pos` = hero + 0x80 = `motion.pos`.

- `VIA_BASE(g_hero)`, which is `hero_globals_base + 0xE1D`, is the same object: some functions keep the address of a
  base in a register and add to it ([fake bases](conventions.md#fake-bases)).

Layout overview (offsets absolute in `Hero`):

| Offset | Record | Size | What |
|---|---|---|---|
| 0x000 | `f32[16]` x2 | 0x80 | two matrices (unnamed) |
| 0x080 | `HeroMotion motion` | 0x110 | position, rotation, velocities |
| 0xD30 | `Manip manipulators[7]` | 7 x 0x40 | turns of joints, attached while `rand_timer` runs |
| 0xEF0 | `Manip clank_manipulators[4]` | 4 x 0x40 | the same for Clank on the back |
| 0xFF0 | `HeroRandTimer rand_timer` | 0xC | random-interval timer |
| 0x1090 | `HeroItemSlot items[7]` | 7 x 0x50 | item slots; slot 0 = equipped gadget |
| 0x1670 | `MobyTrail trail` | 0x140 | ring of moby copies following the hero moby |
| 0x17B0 | `MobyTrail wrench_trail` | 0x140 | the same behind the thrown Wrench |
| 0x18F0 | `HeroEase item_eases[3]` | 3 x 0xB0 | eased records, used when an item is ready |
| 0x1D90 | `Manip slot5_spin` | 0x40 | turns the item of slot 5 |
| 0x2080 | `struct Moby *moby` | 4 | the hero's moby |
| 0x2084 | `HeroState state` | 0x20 | state machine |
| 0x22A8 | `HeroHealth health` | 0xC | hit points |

### HeroState

`HeroEnterMoveState` sets a new state and keeps the old one in `prev*`: see [hero.md](hero.md#state-and-control-mode).

### HeroItemSlot

Seven slots; slot 0 is the gadget in the hand, and the last one is used too (`devastator_update`). The arrays for the
change of items are as long.

### Manip and HeroEase

`Manip` (`include/structs/manipulator.h`) is the first 0x40 bytes of the 0xB0-byte `HeroEase`. `HeroEase` adds
rot/pos, velocities, targets, `kind` (+0xA2), `accel`, `max_speed`, `scale`, and rebuilds
`quat`/`scale3`/`translation` each frame; `attach_manipulator` hands that part to the moby. `MobyTrail`,
`HeroRandTimer`, `HeroVelocityKey`: see structs/hero.h.

## PadState (`include/structs/pad.h`)

0x350-byte singleton **`g_controller_state`** (some level code reaches it as `VIA_BASE(g_controller_state)`). Per frame, in `src/game/system/pad.c`: `UpdatePad` ->
`poll_pad_device_state` (per-pad poll) -> `process_pad_input`.

What the buttons and sticks do for the game, in short: [system.md](system.md#the-controller-padc). Here are the details.

### Button bits

From the first two report bytes (`process_pad_input`):

```c
p->raw_held = p->held = ((buf[0] << 8) | buf[1]) ^ 0xFFFF;   /* active-low -> active-high */
```

| Bit | Button | Bit | Button |
|---|---|---|---|
| 0x0001 | L2 | 0x0100 | Select |
| 0x0002 | R2 | 0x0200 | L3 |
| 0x0004 | L1 | 0x0400 | R3 |
| 0x0008 | R1 | 0x0800 | Start |
| 0x0010 | Triangle | 0x1000 | Up |
| 0x0020 | Circle | 0x2000 | Right |
| 0x0040 | Cross | 0x4000 | Down |
| 0x0080 | Square | 0x8000 | Left |
| 0x10000 | *synthetic*: stick flick (only in `pressed`, see below) | | |

The names are `PAD_...` in structs/pad.h. The table is the standard PS2 report; what the game does with the buttons
agrees with it:

- Left stick: x < 0 ORs 0x8000, x > 0 0x2000, y < 0 0x1000, y > 0 0x4000 (y is negative up). `no_direction` tests
  `held & 0xF000`.
- Mirror swaps exactly 0x8000/0x2000. `mode` 2 keeps only 0x900 (Start|Select).
- Commonest gameplay test: `pressed & 0x40` (Cross = jump) and `& 0x10` (Triangle), then 0x20. Weapon swap tests 0x10
  (Triangle) in `raw_released`.
- Menus close on `pressed_unmasked & 0xD00` (Start|R3|Select) when not locked
  (`src/overlays/shared/pause_menu.c`).

### The held/pressed/released family

Set by `process_pad_input` once per poll:

| Field | Meaning |
|---|---|
| `raw_held` | buttons only (after the mirror swap, before stick directions). `mode` 2 masks it. |
| `held` | `raw_held` plus the left-stick directions as d-pad bits (0x8000/0x2000/0x1000/0x4000) |
| `prev_held` | `held` of the previous poll. UpdatePad restores it from the latch `last_held` before polling. |
| `pressed` | `~prev_held & held`. Plus 0x10000 on a stick flick, and overwritten by key repeat. Forced to 0 while `ignore_polls != 0` (on pad 0 at `g_controller_state`). |
| `released` | `~held & prev_held`. Forced to 0 like `pressed`. |
| `raw_pressed` / `raw_released` | `~prev_held & raw_held` / `~held & prev_raw_held`. As retail has it, these mix the raw and stick-augmented masks. Do not "fix" that. |
| `held_unmasked`, `pressed_unmasked`, `released_unmasked` | copies taken **before** the `mode` masks, with the mirror swap undone (so menus see the physical left/right). Menus read these. |
| `no_buttons` | `held == 0` |
| `no_direction` | `(held & 0xF000) == 0` |
| `stick_moved` | `analog[2]` or `analog[3]` nonzero |
| `mode` | one-shot input lock, reset to 0 after it is applied. 1 clears 0x5030 (Up, Down, Triangle, Circle) from held/pressed/released and zeroes `analog[0..1]`, the right stick. 2 keeps only 0x900 in held/pressed/released/raw_held, sets `no_direction` and zeroes `analog[2..3]`, the left stick. |

`ClearPadInput` zeroes the current masks (not `prev_held`/`prev_raw_held`/`mode`), `stick_moved` and both analog
arrays, and sets `no_buttons = no_direction = 1`. Runs while the device is not ready or its profile is being read.

### Analog values

- `analog[0..3]`: report bytes 2..5, centred on 0x7F, dead zone 0x30, scaled `(d - 0x30) / 0x4C`, clamped to 1,
  signed. Needs a report >= 6 bytes.
- `analog[4..15]`: bytes 6..17 * (1/255), pressure. Needs >= 0x12 bytes.
- Stick roles: d-pad bits and the flick come from `analog[2..3]` (the movement stick), so `analog[2..3]` is the left
  stick and `analog[0..1]` the right one, as in the standard report.
- Pressure order (inferred, standard report): right, left, up, down, triangle, circle, cross, square, L1, R1, L2, R2.
- `analog_unmasked`: copy of `analog` after mirror negation, then re-negated like the `_unmasked` masks.

### Mirror option

Flag byte `gCheatMirroredLevels` = `gCheats + 4`: the mirrored-levels cheat, not a pad setting. When set,
`analog[0]`/`analog[2]` are negated and 0x8000/0x2000 swapped in `held`/`raw_held`; the `_unmasked` copies and
`analog_unmasked` undo it.

### Stick history and flick detector

Each poll stores left-stick magnitude/angle in `hist_mag`/`hist_ang` (rings of 30). If magnitude is now > 0.9:

1. Look back `scale_game_frame_count(4) - 1` polls: stop at the first sample > 0.9; a sample < 0.25 before that is a
   flick.
2. Else, over `scale_game_frame_count(5) - 1` polls, a `FastDiffRots(old, angle)` above 0.9599311 rad (55 degrees) is
   a flick.

A flick ORs 0x10000 into `pressed`. Then `hist_btn[hist_idx] = pressed`, `hist_idx` advances mod 30, `hist_count`
saturates at 30. `reset_pad_history` clears both.

### Key repeat

Only when `rep_rate != 0`. While `held` is nonzero and equals `prev_held`, `rep_timer` counts down; at 0 (or wrap to
0xFF) `rep_timer = rep_rate` and **`pressed = held`** (the whole mask). Any change of `held` reloads `rep_timer =
rep_delay`.

### Polling (`poll_pad_device_state`)

| `profile_state` | Action |
|---|---|
| 0 | read profile (`sce_pad2_get_button_profile` -> `profile`; `model = 0x79` if first word is 0xFFFFFFFF) and actuator block (`sce_vib_get_profile` -> `act`); go to 1, or 2 if the profile is longer than 4 bytes; `ignore_polls = 2` |
| 1 | read report (`scePad2Read`) into `process_pad_input`; count `ignore_polls` down. While nonzero, `pressed`/`released` stay 0 (first two polls give no edges) |
| 2 | clear input |

A device state other than 1 clears input and resets to 0.

## Small shared records (`include/structs/records.h`)

| Record | Size | Layout | Used for |
|---|---|---|---|
| `AnimSeq` | 0x1C + 4 for each frame | `nframes` (u8) at +0x10, `loop_sound`, `trigger_count`, `triggers`, then `frames[]` | animation sequence header (`MobyClass.seqs[]`) |
| `AnimFrame` | | | the head of one frame of a sequence |
| `ObjectRenderClass` | | tables of the levels of detail, normals | header of a tie class |
| `VendorItemPrice`, `LevelState` | | | prices of the vendor; what is kept of a level |

The rows of the camera table (`camera_types[]`) are `CameraType` in `include/structs/camera.h`, and `level_map_selection`
is a `MapState` of `include/structs/map.h`.

## Global singletons

`config/names.tsv` has the address of each name. These are the executable's; a level has its own copy of those above
0x15F000 (`tools/names.py`).

| Name | What | Evidence |
|---|---|---|
| `g_hero` | the hero (`Hero`, 0x2300 bytes) | structs/hero.h |
| `hero_pos` | the place of the hero (`g_hero.motion.pos`) | |
| `g_controller_state` | the pad (`PadState`, 0x350 bytes) | structs/pad.h, `src/game/system/pad.c` |
| `pad_globals_base` | base symbol overlay code addresses globals from: `+0x2460` = the pad; `+0x2600`, `+0x2604`, `+0x2634`, `+0x2610` are also used (flags at +0x2600 tested for 0x2/0x8 in `try_start_hero_jump`, `src/overlays/shared/hero_vehicle_and_collision.c`). What lives at 0x0013A5E0 itself is not established. | grep `pad_globals_base +` |
| `g_current_level_index` | current level index (0..18 for the 19 level overlays, inferred; s32, also read as s16) | `1 << g_current_level_index` level masks in vendor code; `% 19` table index in `src/game/ui/pause.c` |
| `gCheats` | cheat flags, 8 bytes; `gCheatMirroredLevels` is one | `src/game/system/pad.c` |
| `gBolts` | bolts | names.tsv |
| `hero_max_health` | max nanotech | names.tsv |
| `g_game_mode`, in a level `level_game_mode` | what the game does now: `enum GameMode` ([gameplay.md](gameplay.md#game-modes)) | enums/game_mode.h |
| `world_update_time` | frame counter used as the moby clock: `CreateMoby` reuses a slot only when it is >= the slot's `free_until`, and `DeleteMoby` sets `free_until = world_update_time + 2` | `src/game/moby/mobyfunc.c` |
| `gSpecialItems` | special items and progress in the levels, `enum SpecialItem` in `include/enums/special_item.h` | names.tsv |
| `gSkillPoints` | 30 skill-point flags, `enum SkillPoint` in `include/enums/skill_point.h` | names.tsv |
| `gHaveHeliPack` .. `gHavePersuader` | a byte for each item that the player owns: rows of `item_available` | names.tsv |
| `gGalaxyList` | galaxy list (planets in order of discovery) | names.tsv |
| `mc_gamedata` / `mc_leveldata` | game save data blob / 20 level save records | names.tsv |
| `level_moby_killed` | per-level save bits, indexed `[level][save_id >> 5]` | `Moby.save_id` comment |
| `saved_mission_state` | per-level mission rows that `Moby.mission` indexes | `Moby.mission` comment |
| `moby_instance_end` .. `moby_instance_perm_end` | the moby array (pool); `moby_instances` is the base used for the slot index, `g_moby_vars` the 0x80-byte-per-moby pvars area | `src/game/moby/mobyfunc.c` |
| `resident_moby_class_count` | number of registered moby classes (next class slot) | `src/game/system/loaders.c` |
| `resident_class_slot_by_id[oClass]`, `resident_class_id_by_slot[slot]`, `moby_class_resources[slot]`, `moby_class_updates[slot]` | class tables: oClass -> slot (0xFF = not loaded), slot -> oClass, slot -> class header, slot -> update function | `src/game/system/loaders.c`, `src/game/moby/mobyutil.c` |

The `collected`/`killed` tables that `save_id` indexes are in each level's own BSS, not a global (e.g.
`novalis_checkpoint_level_state`, `gaspar_checkpoint_level_state`).

## Addresses: PAL vs US

`FUN_Lxx_...` names and US addresses in header comments come from the NTSC decomp. In this data region US is 0x100
lower. Always use PAL in code.

| What | US | PAL |
|---|---|---|
| pad | 0x13C940 | 0x13CA40 |
| hero | 0x13F350 | 0x13F450 |
| mirror flag | 0x15EDB4 | 0x15EEB4 |
