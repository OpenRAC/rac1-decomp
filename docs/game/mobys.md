# Mobys

A moby is any game object: Ratchet's model, enemies, bolts, crates, gadgets, projectiles, platforms, effects,
invisible level logic. The fields: `include/structs/moby.h` and
[data-structures.md](data-structures.md#moby-includestructsmobyh). The words of this page are explained in the
[guide](README.md#words). A port must keep when a slot is used again, the order of updates, and the tests of the flags
around an update: they can be seen in the game.

Four questions that this page answers:

- How does a moby come into the level? [Lifecycle](#lifecycle), and for the placed ones
  [which mobys are there](#which-mobys-of-a-level-appear).
- When does its code run? [The per-frame update loop](#the-per-frame-update-loop).
- Which code? [Binding classes to update functions](#binding-classes-to-update-functions).
- What helpers does the code have? [What mobys share](#what-mobys-share).

## Identity

- `pclass` -> `struct MobyClass`, the class record (`moby_class_resources[slot]`): model, collision, default
  scale/flags, `seqs[]` (+0x48), `callbacks` (+0x2C).
- `oclass` (s16, 0xA6): RaC1's class number, as in debug strings ("Moby 28(Footsoldier)") and `UpdateMoby_<oClass>`
  roles.
- `class_slot` (u8, 0x22): per-level registration slot. `resident_class_slot_by_id[oClass]` -> slot (0xFF = not
  loaded); `resident_class_id_by_slot[slot]` -> oClass.

## Memory: the moby array and pvars

- One array of 0x100-byte slots. `CreateMoby` searches `moby_instance_end` .. `moby_instance_perm_end`;
  `moby_instances` is the slot-index base (`InitMobyInstance` stores `idx << 16` in `pose_key`, `idx` in `index`). Slots
  below `moby_instance_end` are the level's own mobys, and `DeleteMoby` marks them so that they are never used again.
- A moby made by `CreateMoby` has **0x80 bytes of pvars** at `g_moby_vars + idx * 0x80`, set to zero: the class's
  private state. A moby that the level places has a block of the size that its class needs, with the values from the
  level file. More on the structs: [pvars.md](pvars.md).

### Which mobys of a level appear

The gameplay file of a level lists its placed mobys. When the level loads, and again after the hero dies,
`load_level_gameplay` (`src/overlays/shared/level_gameplay_loading.c`) decides for each whether it is there, by its
flags (`enum MobySpawnFlags`), its mission and what the save and the last checkpoint know about it. A moby without flags
is always there. The table of the flags is in [system.md](system.md#loading-a-level), "Which mobys are there".

After that the code of a class can still remove its moby in state 0, for example when it was collected before. And a
moby that is there runs and is drawn only near the camera: [Distances and visibility](#distances-and-visibility).
Spawners make more mobys during play with `CreateMoby`.

## Lifecycle

### Registering a class (level load)

`register_moby_class` (`src/game/system/loaders.c`; takes the class data, two more arguments and the oClass):

1. Next slot `resident_moby_class_count`: fills `resident_class_slot_by_id` (oClass -> slot),
   `resident_class_id_by_slot` (slot -> oClass), `moby_class_resources` (slot -> data).
2. `assign_moby_class_data` (`src/game/moby/mobyutil.c`) looks oClass up in the `{key, a, b}` table
   `resident_class_defaults` (key -1 ends): `a` (update function) -> `moby_class_updates[slot]`, `b` (6-word table) ->
   `MobyClass.callbacks`.
3. Bumps the slot count. With non-null data: keeps its +0x2C word in `resident_class_file_callbacks[slot]` and
   calls `prepare_resident_class_render_data`.

### Spawning

`CreateMoby(oClass)` (`src/game/moby/mobyfunc.c`):

- Takes the first slot with `state >= 0xFE` **and** `world_update_time >= free_until` (`world_update_time` = frame
  clock).
- 0xFE = free; 0xFF = free tail (taking it writes 0xFF into the next slot, moving the mark up).
- Calls `InitMobyInstance`, sets and zeroes `pvars`, decrements `num_spawnable_mobys` if nonzero. On failure prints
  "... Time: %d, oClass: %d" and returns 0.

`InitMobyInstance(moby, oClass)` zeroes the 0x100 bytes, then sets:

- `alpha = 0x80`, `class_slot = resident_class_slot_by_id[oClass]`, `oclass = oClass`.
- 0xFF ("none"): `group`, `hit_slot`, `bounds_frame`, `lod_dist`, `loop_sound`, `sound_slot`.
- `occlusion = 0x7F80`; the 64-bit word at 0x38 = `0x0040404000000000`; bytes 0xA0..0xA3 = 0x7F, 0x7F, 0x80, 0x80.
- `update = moby_class_updates[slot]`; 0 sets flag 0x2.
- With a class header: `pclass`, `lod_dist` (`class.lod_dist`), `flags |= class.flags`, `collision`, `scale`,
  `anim_time` = 1.0, 0x5C = 1.0; glow sets flag 0x10; `has_shadow` sets `shadow_range = 0x18` and flag 0x400;
  `class.metal_part_count` not 0 sets `metal_dist = 0x18`; then the sequence rules after `update_moby_animation_state`.
- Without: `pclass = 0`, `flags |= 5`, `collision = 0`.

The 0x38 store puts 0x40 bytes at 0x3D-0x3F, so while the moby lives this place is `light`, the light on
it ([below](#light-and-surroundings)). `DeleteMoby` overwrites all 8 bytes.

Spawners then fill per-use fields. Example: `create_menu_preview_moby` (`src/game/ui/pause.c`) returns 0 if
`resident_class_slot_by_id[oClass] == 0xFF`; else creates the moby, sets `update_dist = draw_dist = 0xFF`, `state =
0`, `visible = 1`, runs the post pass `refresh_moby_spatial_bounds` once, tints it (`set_moby_light(o,
0x202020, ...)`), and sets `metal_dist = 0x18` if the class has metal parts. Beams use 0x7F distances.

### Deleting and respawning

- `DeleteMoby`: `state = 0xFE` (0xFD below `moby_instance_end`), `free_until = world_update_time + 2`,
  `update_moby_grids(m, 0x80807F7F)`. The slot cannot be reused this frame or the next.
- `delete_moby`: `DeleteMoby`, then `free_until = world_update_time` (reusable at once).
- Respawning classes (e.g. 1885) build on `free_until` and slot states.

### States

`state` (0x20) below 0x80 is the class's own state machine. Reserved:

| state | meaning |
|---|---|
| 0x00..0x7F | alive; meaning is per class (update functions `switch` on it) |
| >= 0x80 | skipped by the update loop (signed `lb` + `bltz`) |
| 0xFD | deleted, slot below the dynamic pool |
| 0xFE | free / dead; reusable once `world_update_time >= free_until` |
| 0xFF | free tail mark of the pool |

## The per-frame update loop

`update_visible_resident_objects` (`src/game/moby/mobyutil.c`):

```c
/* Shortened: the real one has the call in assembly. */
for (m = build_resident_visibility_list(); m != NULL; m = m->next) {
    if (m->state >= MOBY_GONE) continue;
    if (!(m->flags & MOBY_NO_ANIM)) advance_moby_animation(m);
    if (m->update) m->update(m);
    if (!(m->flags & MOBY_NO_BOUNDS)) refresh_moby_spatial_bounds(m);
}
```

- `build_resident_visibility_list` (assembly) makes the list: it walks the array to the 0xFF tail, skips
  `MOBY_NO_UPDATE`, and takes those that were in view (`visible`), that are nearer to the camera than `update_dist`, or
  that have 0xFF there. When one of a group is taken, all of the group are. It links them through `next`, those of one
  class after each other.
- `advance_moby_animation` and `refresh_moby_spatial_bounds` are assembly too: the animation before the update, and
  the matrix, the bounding sphere and the place in the grid after it.
- Also called from pause code (`pause_menu.c`, `src/game/ui/pause.c`): some menus keep mobys ticking.
- Changes a moby makes to another are seen by later mobys in the same frame.

### Distances and visibility

- `update_dist` (0x30): update radius, 0xFF = always.
- `draw_dist` (0x32, s16) and `visible` (0x31) drive drawing (`DrawMobys`, `DrawMobyList`). Per-class distances:
  `InitMobyClassDists` / `StashMobyClassDists` / `RestoreMobyClassDists` (`mobyfunc.c`).
- `occlusion` (0x36) default 0x7F80; `shadow_range` (0x7F) in units of 1024.

### Save id, mission and the collected/killed tables

- `save_id` (u16, 0xB2) indexes the level's `collected[]`/`killed[]` tables (per-level BSS) and save bits
  `level_moby_killed[level][id >> 5]`. Collect-once classes test it at init, e.g.
  `novalis_checkpoint_level_state.collected[(short)moby->save_id] != 0`
  (`src/overlays/shared/water_pool_and_sand_mouse.c`). `killed[]` stores "spawn slot + 2"
  (`src/overlays/shared/sentrybot.c`).
- `mission` (0xB0) indexes the level's row of `saved_mission_state`; `MISSION_NONE` (0xFF) means that it belongs to no mission. Level code writes
  `collected[save_id] = mission + 2` (`src/overlays/l01_novalis/rocks_and_sandmouse.c`). Shared helpers:
  `mission_set_done`, `SetDeathBits`.
- `parent` (0xB8): spawner; its byte 0xB1 is a per-level id.
- `command` (0xBC): a byte with a meaning of its own for each class. Often another moby writes it; see
  [below](#commands-between-mobys).
- `group` (0x21): index into `D_Lxx_001ABCC0` (0xFF = none), e.g. class 871's mine groups.

### Commands between mobys

There is no common list of numbers for `Moby.command`: 1 mostly means "go", "it is done" or "pressed". These are the ones
in the shared code. The levels have more of their own.

| Class | Values | Who sends | Who reads |
|---|---|---|---|
| missiles of the Devastator, Giant Clank, the RYNO, the Visibomb, the Sentrybot | `enum MissileCommand`: 1 hit a wall, 2 hit a moby | the missile, or the gun when a wall is in the way | the missile, which explodes |
| mine, bomb | `MINE_GOES_OFF`, `BOMB_GOES_OFF` (1) | itself; the bomb also from its glove, when a wall is in the way | itself |
| the one who gives the prize of a race: the race girl (Rilgar), the CEO (Kalebo III) | `enum RaceCommand`: 1 won, 3 again; nothing found sends 2 | `update_hero_hoverboard_race_progress`; 3: the box after a race (`freeze.c`) | its own update |
| hoverboard | `enum HoverboardCommand` | the hero's movement, each frame | the board, for its exhaust |
| train of Kerwan | `enum TrainCommand`; 6 `TRAIN_HAS_ARRIVED` | the train | the train; the Infobot on it, which then flies on |
| trigger of a camera scene (737) | `CAMERA_TRIGGER_STARTS` (1), 0 ends it | the train, the Snagglebeast, a device of Orxon, or itself | itself |
| Trespasser | 1 while the player holds the button | itself | the lock (`trespasser_pad_and_background_ships.c`) |
| holder of an energy sphere (1038) | 1: the sphere is gone | itself | force fields and fences that hang on it |
| spatial trigger (258) | 1 inside, 0 outside | itself | itself; the state follows it |
| rail obstacle (Kalebo III) | 1: the hero hit it | the hero on a rail | the obstacle |

In some classes the byte is only a counter or an amount: the frames of a dented or ticking crate, of a ring, of a boost
pad and of a light before it begins; and 50 for a ship in space, which is how bright its flames are.

### Animation fields

| Field | Off | |
|---|---|---|
| `frame`, `next_frame` | 0x50, 0x51 | current frame / frame in `next_seq` (blend source) |
| `seq`, `next_seq` | 0x52, 0x53 | sequence id into `pclass->seqs[]`; 0xFF = a kept pose, for a blend: `frame` is its row in `debug_font_buffer`, which serves for this too, 2048 bytes each |
| `anim_time`, `anim_speed` | 0x54, 0x58 | `InitMobyInstance` sets 1.0, or `anim_speed = 0` for a still one-frame class |
| `cur_frame_data`, `next_frame_data` | 0x68, 0x6C | refreshed from the class's sequence table (`update_moby_animation_state`) |
| `anim_flags`, `anim_trigger_count` | 0x70, 0x7E | |
| `manips` | 0x64 | joint manipulators |

`seqs[i]` -> `AnimSeq` (`include/structs/records.h`, u8 `nframes` at +0x10); `MobyClass.seq_count` (+0x0C) bounds
`seq`. Entry points (more in names.tsv): `MobySetAnimation`, `MobyBlendAnimation`, `blend_moby_animation_ex`,
`MobyAnimProc`, level helpers `MobyAnimAdvance` and
`evaluate_moby_anim_pose_level`.

## What mobys share

The level code has many helpers that all kinds of mobys use. They are in `src/overlays/shared/`: most in
`moby_ground_collision.c` and `moby_path_and_manipulators.c`.

### Asking the collision

In `collision_queries.c`, handwritten assembly. Each returns whether there is a hit, and writes it to `coll_hit_result`
([collision.h](../../include/structs/collision.h)); `coll_sphere_mobys` returns how many mobys it found instead, and
lists them in `coll_sphere_moby_hits`. `except` is a moby that does not count, and `flags` are
the `COLL_*` of [ground_type.h](../../include/enums/ground_type.h). Without a hit the result from before stays. What is
asked must be inside of the level (0 to 1024 on each axis), or there is no hit.

| Function | Asks |
|---|---|
| `coll_line(from, to, flags, except, hit)` | a line |
| `coll_sphere(radius, place, flags, except)` | a ball |
| `rig_probe(radius, height, place, flags, except)` | an upright capsule, such as the one around the hero; `place` is the middle of its lower ball |
| `coll_sphere_mobys(radius, place, flags, except, hit)` | a ball, against mobys only |
| `coll_sphere_hero_groups(radius, place)` | a ball, against the walls that only stop the hero |

`CollType` says what sort of ground the last hit was on, and `coll_sound_class` which of three sorts of steps it makes.
For a quick answer, `ground_height_at` reads the height map of the level: a byte for each square of 1 by 1.

### Moving

- `MoveMobyWithCollision` moves a moby as a ball, out of what it hits and up onto the ground.
- `move_moby_xy_with_collision_constraints` moves it over the ground, along walls, and not up or down high steps.
- `MobySteerToward` walks a moby to a place, and `walk_moby_to_place` first turns it to that place. BUG: it can walk
  backwards for a few frames when it does not face the place any more.
- `update_object_wander_movement` walks about near a home place, and away from the hero.
- `update_arc_motion` does a hop.
- `Spring`, `SpringTurn` and `SteerAngleWithVelocity` move a number or an angle softly to a goal.
- `RotateWithMoby` and `get_moby_ride_from_poses` are for what stands on a moby that moves.

### Paths

A path (`LevelPath`, [path.h](../../include/structs/path.h)) is a list of points. The level numbers its paths. Many
functions take a path in one of two ways:

- **As a way to go along.** `sample_path` moves a distance along it (BUG: unless the path is a ring, it cannot go
  back from the last point), and `find_nearest_path_point` finds where a place is nearest to it. Some paths have points that are all the same distance apart (`path_sample_at_distance`), and some
  mobys take a smooth curve through the points (`particle_spawns_and_path_splines.c`).
- **As a wall, seen from above.** It stands between two points unless `w` of both is 0.
  `line_crosses_path` tells whether a line crosses it, `find_path_crossing` also where, and
  `push_point_out_of_path` pushes a place out of it.

`find_straight_ways_between_path_points` finds which points of a path an enemy can go to in a straight line, without crossing
such a wall. `is_point_in_cylinder`, `is_point_in_sphere` and `point_in_path_xy` test areas.

### Hits

[weapons.md](weapons.md#how-a-hit-is-sent) says how a weapon sends a hit. For the moby that gets it:

- `ComputeHitResponse` works out the damage and how it is pushed, from its weight (`MobyTargetInfo`).
- `InitKnockback` starts to throw it away and `step_moby_motion` does a frame of that: it falls, bounces off walls,
  breaks crates and slides until it stands.
- `StartColorFade` and `StepColorFade` let its light flash. BUG: a hit while the colour goes back makes it jump.
- `get_strongest_hit` takes the strongest hit of a moby that has parts.

`select_auto_aim_target_moby` finds what a shot goes for. An enemy nearer than 7.5 units and less than 60 degrees off
is taken at once; of the others it is the nearest that the camera can see and that is close to the direction. BUG: it
does not write the height to aim at for the near one, and once it has found something it measures the direction from
that.

### Bolts

`spawn_randomized_bolt_drop` drops bolts worth a random number between two, twice as much in challenge mode. They are
of 50, 20, 5 and 1. When there are few free mobys (`DROP_THREE`) it drops three, worth 150 at most. BUG: of the two
sets of three that it tries, it takes the one that is further from the right number.

The game adds up what is dropped by mobys whose mission is done already, and so knows how many bolts a player gets in a
minute of play. It uses that for the next such drop of less than 500:

| Bolts in a minute (half of it in challenge mode) | The drop |
|---|---|
| up to 90 | times 5 |
| 91 to 149 | times 4 to 2: (190 - n) / 20 as a whole number |
| 150 to 300 | as it is |
| 301 to 351 | a single bolt. BUG: the factor is a whole number below 1, so 0 |
| 352 or more | a tenth, at least 1 |

What becomes larger is at most 500, or 1000 in challenge mode.

### Joints and animations

- A manipulator (`Manip`) turns, scales or moves a joint after the animation. `update_joint_turn` lets a
  `JointTurn` turn one softly, such as a head that looks at the hero; its goal counts for one frame only.
- The cheat for big heads scales the head of enemies: `apply_big_head_cheat`, or `set_joint_turn_cheat_scale` for a head
  that a `JointTurn` turns already.
- A `MobyAnimSlot` plays another animation on some of the joints. There are six for the whole level. BUG: when all are
  used, the next one is taken from the memory behind them.
- A blend that starts between two frames needs the pose of that moment. The game keeps 16 such poses.
- `get_moby_joint_matrix_in_level` and `moby_point_position` tell where a joint is.
- A trail (`MobyTrail`, [hero.h](../../include/structs/hero.h)) is up to four copies of a moby that are where it was up
  to 7 frames ago.

### Light and surroundings

- The light on a moby is in `Moby.light`: numbers of two lights from far away, and a colour. When the moby is deleted
  the same place is `free_until`.
  `get_moby_color` and `set_moby_color` read and change that colour.
- Places in the level have a sample of the light, the echo and the music there. When the hero is put
  somewhere, as at the start of a level, `apply_nearest_environment_sample` takes the one of the nearest such place
  within 8 units.

### Breaking

`spawn_moby_break_fragments` makes the pieces of what breaks. Each is a moby that flies, bounces, and after one to two
seconds explodes or fades out (`tumbling_part_update` in `follow_camera.c`). `SpawnBreakFragment` makes one; where a
number or vector is 0, it takes a random one. BUG: it does not use the gravity that it is given.

### What a moby remembers

Mobys that are far away may lose what they knew. `save_moby_bytes` (`moby_context_table.c`) keeps up to four
bytes of a moby or its pvars in a table, with its save id and class.

## Binding classes to update functions

- Each level's `vtbl` record (`docs/build/overlays.md`, "Roles"): 12-byte entries `{oClass, update function, 6-word
  table pointer}`, ended by oClass -1, tables after it. Registration copies them to `moby_class_updates[slot]` /
  `MobyClass.callbacks`; `InitMobyInstance` sets `moby->update`. Called with the moby in `$a0`.
- `assign_moby_class_data` reads the table as `resident_class_defaults`; manifests put each level's `vtbl` elsewhere
  (0x1EA680 level 0, 0x20BE00 level 1). Copy vs relocation: unverified.
- `python3 tools/overlays.py names` decodes all tables into `config/overlays/names.tsv` (roles
  `UpdateMoby_<oClass>:<levels>`, levels slash-separated). Many roles = likely a generic function.
- `tools/extract/moby_classes.tsv`: editor-label class names from outside tooling, unverified.

### The most widespread classes

1167 classes have an update function somewhere; 916 in one level only; **79 in all 19 levels**. The name of the update
function says best what a class is; where it and the description do not fit, trust the code. Below: the 25
lowest-numbered of the 79 (all in `src/overlays/shared/`). Descriptions condensed from the source comment. "Shared" =
classes using the same function.

| oClass | Update function | Shared | File (`src/overlays/shared/`) | Description (from the source comment) |
|---|---|---|---|---|
| 11 | `vendor_update` | 1 | `bolts_and_wrench.c` | pulsing light-beam moby: spawns a child, fades it with distance to the player, draws it and may trigger the player's grab |
| 13, 14, 15, 16 | `bolt_update` | 4 | `bolts_and_wrench.c` | bolt: lands where dropped, hovers and spins, bounces, flies to the hero when near (or sucked in), leaves a trail, collected on arrival |
| 71 | `wrench_update` | 1 | `bolts_and_wrench.c` | normal wrench swings and its thrown/returning collision sweep |
| 74 | `mine_update` | 1 | `mine_bomb_and_debris.c` | mine: falls and bounces, sticks to what it hits, homes on a nearby target and explodes |
| 112 | `glow_particle_update` | 2 (112, 1192) | `mine_bomb_and_debris.c` | decaying moby: spins down its position fields and fades out |
| 121 | `bomb_update` | 1 | `mine_bomb_and_debris.c` | thrown bomb: flies and spins, bounces once, explodes on a hit or timeout, blast ring grows for 15 frames |
| 122 | `debris_update` | 1 | `mine_bomb_and_debris.c` | falling spark: emits a burst particle, moves, fades, dies out of bounds |
| 149 | `crate_debris_update` | 11 (149, 348, 349, 354-359, 363, 364) | `mine_bomb_and_debris.c` | |
| 153 | `devastator_missile_update` | 1 | `mine_bomb_and_debris.c` | |
| 157 | `devastator_update` | 1 | `visibomb_and_pyrocitor.c` | Devastator: tracks the aimed target, draws the reticle, fires, keeps usage statistics, moves the muzzle light |
| 163 | `visibomb_update` | 1 | `visibomb_and_pyrocitor.c` | arms a pickup-style reaction when the player state allows it |
| 166 | `four_moby_spawner_update` | 1 | `visibomb_and_pyrocitor.c` | |
| 167 | `thruster_pack_flame_update` | 1 | `visibomb_and_pyrocitor.c` | multi-state timed object: random delays pace the stages, which adjust step/scale in its pvars and call the shared callback |
| 168 | `blaster_update` | 1 | `visibomb_and_pyrocitor.c` | Blaster: aims (reticle in first person, auto-aim otherwise), fires a shot with sparks, statistics, muzzle light |
| 172 | `visibomb_missile_update` | 1 | `visibomb_and_pyrocitor.c` | visibomb missile: drift, homing toward the target, arming countdown |
| 175 | `taunter_update` | 1 | `visibomb_and_pyrocitor.c` | |
| 176 | `pyrocitor_update` | 1 | `visibomb_and_pyrocitor.c` | |
| 177 | `tesla_claw_update` | 1 | `visibomb_and_pyrocitor.c` | Tesla claw: tracks up to two targets while fire is held, extends the claw tip, firing states, statistics, light |
| 179 | `trailing_flame_update` | 1 | `walloper_and_beam_effects.c` | follows its parent's flag and spins |
| 180 | `walloper_update` | 1 | `walloper_and_beam_effects.c` | scatters ten fading sparkle quads around the hero |
| 185 | `morphoray_update` | 1 | `walloper_and_beam_effects.c` | Morph-o-Ray: aims it, transforms what it hits over time, keeps its glow light and sound going while held |
| 186 | `doom_bot_update` | 1 | `trespasser_and_throwing_gloves.c` | (no comment; see "M186" below) |

The remaining 54 all-level classes: 188 190 192 203 204 208 209 213 214 222 223 225 226 229 230 270 305 348 349 354
355 356 357 358 359 428 433 454 457 479 500 501 511 562 585 607 618 639 775 804 806 849 1006 1007 1138 1143 1192 1251
1289 1290 1438 1447 1449 1900. `ammo_pickup_update` serves 11 (204 213 214 222 223 225 226 1006 1438 1447 1449).
Regenerate: per oClass, union the levels of all `UpdateMoby_<oClass>` roles in `config/overlays/names.tsv`.

## Classes named by retail debug strings

Verbatim from `strings baserom/overlays/level_NN/data.bin`. In every case the update-function levels (names.tsv) match
the levels holding the string.

| oClass | What the string says | String in levels | Update function (levels) |
|---|---|---|---|
| 28 | `*Error: Moby 28(Footsoldier) with no boundPath / flyPath / introPath / hatch index` | 14, 15 | `plasmabot_update` (14, 15) |
| 557 | `*Error: Moby 557(hoverboat) with no target.` | 14 | `swing_shuttle_update_l14` (14) |
| 610 | `*Error: Moby 610 (wind-control) with no cuboid index (wind pushing hero area)` (also fxAct / fxArea cuboids) | 14 | `wind_control_update` (14) |
| 908, 921 | `Enemy Fighter (moby908) with no flyPath.`; same for `moby921` | 14 | `enemy_fighter_update`, `statue_fighter_update` (14) |
| 923, 1401 | `MineBot (moby923) with no activation cuboid.`; `MineBot (moby1401) ...` (flyPath, exitPath) | 14; 16 | `minebot_update_l14` (14); `minebot_update_l16` (16) |
| 1417 | `Flying Car (moby1417) with no flyPath.` | 14 | `flying_car_update` (14) |
| 1059 | `Illegal Bounding path` / `Illegal Hero Detect path` / `Illegal guard point cuboid` / `Illegal water moby for moby 1059 instance #%d.` | 07 | `SharkigatorUpdate` (07) |
| 871 | `Moby 871 could not find mines for group %d` (and mine-count vs pVar checks) | 07 | `mine_group_update` (07) |
| 1142 | `ERROR! Moby 1142 Equilizer Ammo Spawner has no trigger cuboid!` [sic] | 07 | `equalizer_ammo_spawner_update` (07) |
| 774 | `WARNING! - Moby 774 wasn't expecting a M774_ShipChallengeDone call. ...` | 01, 08 | `the_plumber_update` (01, 08) |
| 947 | `Moby947 maya instance %d HAS NO PATH!!!` | 10 | `path_spark_emitter_update` (10) |
| 1067 | `moby class 1067 REQUIRES a link to dataProcessor class 1073!!` | 10 | `force_field_picture_update` (10); 1073: `jitter_strand_grid_update` (10) |
| 1181 | `could not link next / prev on moby type 1181 #%d` (a linked list of instances) | 09 | `airship_chain_link_update` (09) |
| 1885 | `Moby 1885 UID:%d could not find a moby to respawn at time %d!` (a respawner) | 09 | `spawner_1885_update` (09, 13) |
| 427 | `moby 427, instance %d requires both path fields to run!!! DELETING MOBY FROM LEVEL!!` | 04 | `BlargTrooperUpdate` (04) |
| 1120 | `Moby 1120 %d has no segment switch!` | 04 | `suck_cannon_update` (04) |
| 1290 | `Moby 1290 %d has no segment switch!`, `Moby 1290 %d needs a cut scene!` | all 19 | `pilots_helmet_update` (all 19) |
| 899 | `Bad path data on moby class 899, maya instance %d` | 03 | `path_mover_spawner_update` (03) |
| 111 | `no path for moby 111 #%d: killing` | 13 | `blarg_space_fighter_update` (13) |
| 6 | `No trigger for moby 6 instance %d. Deleting` | 13 | `moby_volume_trigger_update` (13) |
| 794 | `M794 %d trigger %d = moby %d (oClass %d)` (an effect/trigger moby) | 10 | `force_field_update_l10` (10) |
| 671 | `M671 texture w count = 0.0, correcting to 1.0`, `... greater than max texture tile count (8)` (texture tiling) | 08 | `fire_update` (08) |
| 186 | `Hey, M186 init should be earlier!` (an init-order check) | all 19 | `doom_bot_update` (all 19) |

- "UID" = per-level instance id; "maya instance" = level-editor instance number. Neither is the slot index.
- "Mystery 774" is in the literal pool (`lit.bin`) of levels 01 and 08, not in `data.bin`; `M774_ShipChallengeDone` is
  in both levels' strings. No name for 774 is established.
- Without an oClass in the string: "Hovertank" (level 14; bomb/bound/ exit/intro paths), "Kamikaze" and "Bigship moby"
  (level 09).
- Generic init-code strings: `Moby Class %d Instance %d has no pVars!  May be in the art file.` (10), `cleaned up
  moby:%d (oclass:%d)` (00), `internal moby sound mismatch on moby %d` (00).

More retail strings per level: [datamining.md](datamining.md#5-per-level-strings-and-npc-names).

## Tips for decompiling and porting moby code

- **Start from the role** in `config/overlays/names.tsv`. Don't specialise a function shared by many classes.
- **Include `structs/moby.h`, `structs/hero.h`, `structs/pad.h`, `structs/vector.h`**, not private copies. The pvars
  need a struct of the class, cast from `moby->pvars` (u8 *): [pvars.md](pvars.md).
- **Get signedness/width right.** `state` is read signed by the loop (`lb`, `bltz`) but compared `>= 0xFE` elsewhere;
  `save_id` is u16 used as `(short)`; `draw_dist` s16, `update_dist` u8. A wrong type changes `lb`/`lbu`/`lh`/`lhu`
  and, in a port, behaviour at 0x80/0x8000.
- **Use the conventions:** delete with `DeleteMoby`, not by poking `state`; test `resident_class_slot_by_id[oClass] !=
  0xFF` before spawning.
- **Order and timing are behaviour.** Out-of-range mobys don't tick (timers freeze). Level frame counts often go
  through `scale_game_frame_count` ([gameplay.md](gameplay.md#frames-and-time)); keep the scaling.
- **Handwritten asm stays asm** (`build_resident_visibility_list`, `advance_moby_animation`,
  `refresh_moby_spatial_bounds`, `update_moby_grids`, ...; `config/handwritten_asm.txt`; VU0 macro ops, scratchpad). A
  port needs exact C reimplementations (list order, float results). Post-matching rewrites keep them marked as asm.
- **Grep the level's `data.bin` strings** for the oClass before naming a class or pvar.
- **Check callees against their asm** (argument registers read, `$v0`/`$f0` set). Update functions take exactly one
  argument.
