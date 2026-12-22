# The hero

How the player character works: Ratchet, and Clank, Giant Clank and Ratchet in the Hologuise, who all use the same
record `g_hero` (`include/structs/hero.h`) and the same code. The files:

- `include/overlays/shared/hero_*.inc`: the functions that differ from level to level, one text each. The three big ones
  are `hero_enter_state.inc` (`HeroEnterMoveState`, which starts a state), `hero_update_movement.inc`
  (`hero_update_movement`, which moves the hero) and `hero_update_transitions.inc` (`hero_update_transitions`, which
  looks for the next state). [All of them](#one-source-many-levels).
- `include/enums/hero_state.h`: the states and control modes, with a comment on each.
- `include/overlays/shared/hero_features.h`: what the hero can do in which level.
- `src/overlays/shared/hero_*.c`: the parts, such as collision, items, look and vehicles.

Tags: (seen in game code) is what the matched C does, and holds for every line without a tag. (libdl) is a name from the
player state list of [libdl](https://github.com/Dnawrkshp/libdl), a library for modding Deadlocked (MIT licence), whose
list is a later form of this one; it is used only where this code does the same. (assumed) has no proof. Nothing was
watched in the running game.

Speeds here are per second. The code has them per frame, as `g_frame_time * speed`. Times are in [ticks](README.md#words). Lengths are world units.

## One frame

`coordinate_hero_frame_update` is the whole frame of the hero:

1. Outside the map (x or y below 2 or above 1022) the screen fades to black and the hero starts again; nothing else
   happens in that frame.
2. If the hero is not plain Ratchet (`vehicle_mode` is not 0), `update_hero_in_vehicle_mode` does a frame of its own,
   with the same main steps.
3. `advance_hero_animation` moves the animation on.
4. `hero_update`:
   - finds which way is down (`gravity_mode`) and reads the stick, or the D-pad if the stick is near its centre;
   - `hero_update_movement`: one `switch` on the state, which sets the velocity and the turn for this frame;
   - writes the position and yaw histories and the rotation matrices, and sets the size of the collision capsule;
   - `update_hero_motion_and_collision_probes`: moves the hero through the collision, and finds the ground. It looks for
     a wall ahead every third frame, and for an edge ahead every fifth;
   - `update_hero_timers_and_reach_state`: counts the timers, and starts the hero again when they are below z 1.
5. `apply_hero_ground_effects`: turns the kind of ground (`ground_type`) into the `on_*` flags of
   the hero, and starts the states that the ground forces: slide, quicksand, burning, sinking.
6. `check_ledge_grab`, `find_grind_rail` and `find_hanging_rail` look for something to hold on to.
7. `hero_update_transitions`: one `switch` on the state, which starts the next one.
8. The rest is for the eye and the ear: late sounds, the head and arms that follow a target, blinking, the moby, the
   items in the hands, the sounds and effects of the animation, the cheat inputs, the map, and the light.

So a new state is chosen after the hero has moved, and moves them for the first time in the next frame.

## State and control mode

`g_hero.state.current` is the state (`enum HeroStateId`): exactly what the hero does. `g_hero.state.control_mode`
(`enum HeroControlMode`) is the kind of move. Twelve kinds of jump are twelve states, but one mode, `HERO_MODE_JUMP`.
Other code mostly asks for the mode. `state.step` is a small counter inside a state, for example which swing of the
wrench it is. `state_timer` counts the frames of the state, `control_mode_timer` those of the mode, and `step_frames`
those of the step. The numbers of `step` have names in `include/enums/hero_state.h` (`STEP_...`): walks or runs, dives,
brakes at the end of a Swingshot pull, falls from high up.

**Starting a state.** `HeroEnterMoveState(state, play_anim)`:

1. Says no (returns 0) in some cases. A dead hero changes only to a forced cutscene. During cinematic modes 2 and 6 only
   a forced change works (`play_anim` 2). A hero without health who falls or is thrown back can only fall on or die.
2. Copies the state, mode and timer into the `prev` fields, and the previous ones into the `prev2` fields. Many choices
   depend on where the hero came from.
3. Undoes what the old state may have changed, such as hidden items. Every state that is not one of the Hologuise's
   takes the Hologuise off, apart from standing, looking and walking to a spot.
4. Runs the part of the state: mode, camera (`camera_id`), first speeds, animation. A state can hand over to another
   one here: `IDLE` on ice becomes `ICE_RUN`, on a slope `SLIP`.
5. Brings back the items and boots that the old state had put away, stops the looping sounds if the mode changed, and
   sets the timers to 0.

`play_anim` 0 keeps the animation that is playing.

**Ending a state.** `hero_update_transitions` asks in this order, and the first that applies wins:

1. a hit (`hero_check_damage`);
2. no health left while standing or running: `DYING`;
3. an item button (`process_hero_equipped_item_input`);
4. into the water, and between surface and depth;
5. a weapon that fires by a state of its own (`try_start_hero_weapon_fire_state`);
6. below the bottom of the level and more than 2 above any ground: `FATAL_FALL` (not Giant Clank);
7. the `case` of the state, for example `IDLE` to `RUN` when the stick is pushed by more than 0.22.

Triangle (quick select, or the last weapon with a double tap) is read between 5 and 6, in any state.

Other code can start a state too: turrets and ships start `RIDE`, the vendor and the scenes `CUTSCENE`, and the
Snagglebeast `BEAM_HELD` while its beam holds the hero.

**States whose names need a word:**

| State | What it is |
|---|---|
| `SLIDE` | carried along a path by `GROUND_SLIDE` (libdl: slide) |
| `THRUSTER_SLAM` | the slam with the Thruster-Pack; `WRENCH_SLAM` is the one with the Wrench |
| `WRENCH_THROW`, `GLOVE_THROW` | throws the wrench; a glove throws a bomb or a mine |
| `GRAPPLE_SHOOT`, `GRAPPLE_PULL`, `GRAPPLE_HANG` | Swingshot: throws the hook, flies to the target, hangs from it |
| `GRAPPLE_SWING`, `GRAPPLE_SWING_FALL` | Swingshot: the whole swing, and the fall after it |
| `QUICKSAND_STUCK`, `QUICKSAND_JUMP` | stuck in quicksand, and the jump out |
| `DEADLY_GROUND_SINK` | goes under in deadly ground or quicksand |
| `BURN_JUMP`, `BURN_DEATH`, `CLANK_BURN_DEATH` | thrown up by burning ground, and burnt to death (libdl: lava) |
| `FREEZE_IN_WATER` | dies in `GROUND_ICE_WATER`: floats while an object fades in around the hero; ice water that freezes (assumed; libdl) |
| `ELECTRIC_DEATH` | killed at once by moby 1259 or 1368; electric (assumed; libdl) |
| `DYING_UNDERWATER` | killed at once by moby 655, in the water or on a ledge |
| `ZIPLINE` | hangs from a rail and slides along (libdl: zip) |
| `BEAM_HELD` | held in the Snagglebeast's beam |
| `OLD_HOVERBOARD` | an older kind of board, left over |

Nothing in the C starts the states `JUMP_12`, `ITEM_RELEASE_WAIT_39`, `OLD_HOVERBOARD`, `CUTSCENE_99` and `RUN_126`.

## Jumps

All jumps share one `case` in the movement and one in the transitions. What makes them different is what the state sets
when it starts:

| State | How | Needs |
|---|---|---|
| `JUMP`, `RUN_JUMP` | Cross | |
| `DOUBLE_JUMP` | Cross again near the top, after 14 frames | |
| `HELI_JUMP`, `THRUSTER_JUMP` | R1 or R2 and Cross, standing | Heli-Pack, Thruster-Pack |
| `PACK_JUMP`, `PACK_LONG_JUMP` | the same while running | Heli-Pack, Thruster-Pack |
| `HIGH_JUMP` | R1 or R2, Cross and a push of the stick, not forwards, within 12 frames | |
| `WALL_JUMP` | Cross while `wall_jump_window` runs | |
| `WATER_JUMP`, `LEDGE_JUMP`, `GRIND_JUMP` | out of the water, up from a ledge, off a rail | |

- The hero leaves the ground at `takeoff_frame`. Before it they only crouch.
- The push is `sqrt(2 * jump_height * jump_gravity)`, so the jump goes exactly `jump_height` high. Holding Cross in the
  first 15 frames raises it from `jump_height_start` toward `jump_height_max`.
- `THRUSTER_JUMP`, `HELI_JUMP` and the jump from deep water follow a table of speeds instead (`velocity_keys`).
- The animation is fitted to the flight: `apex_anim_frame` comes at the top, and `target_anim_frame` at the landing.
- A jump becomes `FALL` after `jump_max_frames`, or past its top when the ground is farther than `fall_start_distance`.
- Holding Cross in the air glides (`PACK_GLIDE`). R1 or R2 in the air with the Thruster-Pack slams down.
- No fall is faster than 50.
- How high each jump goes, and the wall jump in detail: [hero_motion.md](hero_motion.md#jumping).

## Water

- 0.25 to 0.85 deep, the hero wades (`WADE`). Deeper, they are at the surface (`WATER_SURFACE_MOVE` and
  `WATER_SURFACE_ENTRY`, which is also the rest there).
- Square dives, Cross goes up. Swimming is 3 fast, and 7 with R1 or R2 held and the Hydro-Pack (`HYDRO_PACK_DASH`).
- `underwater_air` goes from 10000 to 0 in 15 seconds, then `DROWN`. With the O2 Mask it does not go down.
- The Hydrodisplacer has three states: start, use, and end.

## Ground that does something

| `ground_type` | What happens |
|---|---|
| `GROUND_ICE` | `ICE_RUN`: speed is kept, and the stick changes it slowly |
| `GROUND_SLIPPERY` | `SLIP`: slides down |
| `GROUND_MAGNET` | Magneboots: `magnet_mode` 1. The way down is the ground's normal, so the hero runs on walls. `MAGNET_RUN`, `MAGNET_ATTACK`; `MAGNET_JUMP` is only an animation |
| `GROUND_SLIDE` | carried along a path of the level (`slide_path_update`); the stick steers little |
| `GROUND_QUICKSAND` | stuck. Two jumps out are possible, each after a longer wait. 1.2 below the surface, or after 170 frames, the hero starts again |
| `GROUND_DEADLY` | as quicksand without the jumps, 150 frames |
| `GROUND_BURNING` | costs health and throws the hero up. The third time in a row, or without health, they die; on Orxon at once, on Blarg only without health |
| `GROUND_ICE_WATER` | dead at once |
| `GROUND_JUMP_BOOST` | on the hoverboard levels: jumps from a rail and on the hoverboard go higher |

## Things to hold on to

- **Ledges.** `check_ledge_grab` finds an edge in front of a falling hero. `LEDGE_HANG_ENTRY` draws them to it,
  `LEDGE_HANG` waits, two states move sideways, and `LEDGE_JUMP` climbs up ([more](hero_motion.md#ledges)).
- **Grind rails.** `find_grind_rail` catches a rail under the feet. In `GRIND` the hero is a point on the rail
  (`rail_segment` and `rail_seg_frac`). Cross jumps, with the stick to a side over to the next rail
  (`GRIND_RAIL_TRANSFER`), and Square swings the wrench. A hit does not throw them off (`GRIND_HURT`).
- **Hanging rails.** `find_hanging_rail` catches a rail with the hands. `ZIPLINE` slides along it,
  up to 14 fast.
- **Swingshot.** One kind of target pulls the hero to it, the other lets them swing while the button of the item is
  held. They must be within 30 and 16, or the range that the target sets ([more](hero_items.md#the-swingshot)).

## Hits

`hero_check_damage` ignores a hit while the hero is dying, hurt, in a ride or a cutscene, or while
`invulnerable_frames` runs. A hit always costs one health. The hero is thrown back at 5.7, Clank at 5, Giant Clank at 7,
and Ratchet in the Hologuise at 5 ([more](hero_motion.md#being-hit)). Giant Clank has a health of their own (`vehicle_hp`, 200 at the start).

## Not on foot

`vehicle_mode` (`enum HeroForm`) says who the hero is. Each form has its own states and its own capsule.

- **Clank** (1): walks, jumps, hangs from ledges, glides with Cross, two punches with Square, commands the Gadgebots
  from a menu on Triangle.
- **Giant Clank** (2): Square punches, up to three in a row; Triangle and Circle are the other attacks.
- **Hologuise** (3): Ratchet as a robot. Circle puts it on and off, with `vehicle_toggle_timer`. Walks at 1.5, cannot
  jump, and every hit or fall state of Ratchet's own ends it.
- **Hoverboard**: no form, but a mode (`HERO_MODE_HOVERBOARD`) with states for the jump from a pad, the crash, the
  splash and the wall. 15 fast, up to 11 more with the boost. See [rilgar.md](rilgar.md) for the race.
- **Turrets and ships**: state `RIDE`. The turret or ship moves the hero.

## One source, many levels

Every level's code holds its own copy of the hero, built with only the parts that the level needs. The source is one
text with switches: the body of each such function is in an `.inc` file. The level's file sets `HERO_LEVEL`, includes
`hero_features.h`, gives the level's names for its data with `#define`, and includes the body. A copy is called as the
shared function with the level in front, as `l06_hero_idle_sequence`.

Levels 0, 4, 7, 9, 10 and 13 share the copy in `src/overlays/shared`, which has everything but the hoverboard. The
others have their own files, in `src/overlays/l*/hero_*.c` and, for some, among those in `src/overlays/shared`. So a
switch that is on for "shared" does not say that Veldin has ice.

| Switch `HERO_HAS_...` | What | shared | 1 | 2 | 3 | 5 | 6 | 8 | 11 | 12 | 14 | 15 | 16 | 17 | 18 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| `ICE` | ice | x | | | | | | | | x | x | | | x | |
| `ICE_WATER` | ice water that kills at once; also `ELECTRIC_DEATH` | x | x | x | x | x | x | x | x | x | x | | x | x | |
| `SWIM` | water | x | x | | x | x | | x | x | x | | x | x | x | x |
| `HYDRODISPLACER` | Hydrodisplacer | x | | | | x | | | x | x | | | | x | x |
| `MAGNEBOOTS` | magnet paths | x | | x | | | | x | | x | x | | x | x | x |
| `SLIDE` | ground that carries the hero along | x | x | | x | x | | x | | | | x | x | x | x |
| `SWINGSHOT` | Swingshot | x | | x | x | x | x | x | x | x | x | x | x | x | x |
| `GRIND` | grind rails | x | | | | | x | x | | | x | | x | x | x |
| `ZIPLINE` | rails to hang from | x | | | x | | | | | | | | | x | |
| `CLANK` | Clank | x | | | | | x | | | | | | | x | |
| `QUICKSAND` | quicksand and deadly ground | x | | x | | x | | | | | | x | | x | x |
| `BURNING_GROUND` | burning ground | x | | | | x | x | | | | | | | x | |
| `GIANT_CLANK` | Giant Clank | x | | | | | | | | | | x | | | x |
| `HOVERBOARD` | hoverboard | | | | | x | | | | | | | x | | |
| `OLD_HOVERBOARD` | old board | | | | | | | | | | | | x | | |
| `CRANK` | cranks | x | x | | x | | | x | | | | x | x | x | x |
| `DEADLY_GROUND` | the kind of ground that is deadly | x | x | x | x | x | | x | x | | x | x | x | x | x |

Two more switches go by the version of the game: `HERO_HAS_V200_FIXES` and `HERO_HAS_HOVER_PACK_FIX` (see
[Versions](#versions)). `HERO_LIQUID_GROUND` is the ground that the hero goes into, which the collision masks leave out:
water where the level has it, else
quicksand, else ice water.

The functions that differ between the copies. A level that has no copy of its own uses the shared one. A few more
level functions still have a text of their own, such as `l05_hero_get_state_aim_pitch`.

| File `include/overlays/shared/...` | Function | Copies |
|---|---|---|
| `hero_bob.inc` | `apply_hero_vertical_oscillation` | 2 |
| `hero_capsule_size.inc` | `update_hero_collision_capsule_dimensions` | 8 |
| `hero_check_damage.inc` | `hero_check_damage` | 9 |
| `hero_clip_velocity.inc` | `clip_hero_velocity_against_probed_surfaces` | 4 |
| `hero_enter_state.inc` | `HeroEnterMoveState` | 14 |
| `hero_enter_vehicle.inc` | `enter_hero_vehicle_mode` | 2 |
| `hero_exit_vehicle.inc` | `exit_hero_vehicle_mode` | 4 |
| `hero_frame.inc` | `coordinate_hero_frame_update` | 3 |
| `hero_ground_contact.inc` | `update_hero_ground_contact_and_surface_slopes` | 8 |
| `hero_ground_effects.inc` | `apply_hero_ground_effects` | 12 |
| `hero_idle_sequence.inc` | `hero_idle_sequence` | 5 |
| `hero_item_input.inc` | `process_hero_equipped_item_input` | 4 |
| `hero_landing_time.inc` | `predict_hero_trajectory_intercept_time` | 3 |
| `hero_ledge_edge.inc` | `probe_hero_ledge_edge` | 2 |
| `hero_ledge_grab.inc` | `check_ledge_grab` | 2 |
| `hero_move_and_collide.inc` | `apply_hero_motion_and_resolve_collisions` | 5 |
| `hero_move_and_probe.inc` | `update_hero_motion_and_collision_probes` | 2 |
| `hero_move_velocity.inc` | `hero_move_state_velocity` | 5 |
| `hero_nearest_rail.inc` | `nearest_rail_point` | 2 |
| `hero_push_out.inc` | `resolve_hero_current_position_collisions` | 6 |
| `hero_stand_or_run.inc` | `update_hero_locomotion_state` | 2 |
| `hero_stand_still.inc` | `set_hero_idle_state_for_vehicle_mode` | 4 |
| `hero_steer_velocity.inc` | `steer_hero_planar_velocity` | 2 |
| `hero_stick_speed.inc` | `update_hero_target_speed_from_stick` | 4 |
| `hero_switch_item.inc` | `hero_switch_item` | 2 |
| `hero_timers.inc` | `update_hero_timers_and_reach_state` | 4 |
| `hero_update_movement.inc` | `hero_update_movement` | 14 |
| `hero_update_transitions.inc` | `hero_update_transitions` | 14 |
| `hero_vehicle_frame.inc` | `update_hero_in_vehicle_mode` | 4 |

## Versions

US and PAL v1.00 are the same here. PAL v2.00 changed (all seen in game code):

- After a state took the Hologuise off, `state.current` is set again. Before, it stayed `IDLE` with the mode of the new
  state.
- The Hologuise slips on slippery ground.
- `MAGNET_RUN` goes back to `RUN` beside the path only when the hero is tilted by less than 45 degrees. Before, any tilt
  would do, and so did 7 frames in the air, more than 1 above the ground.
- `THRUSTER_HOVER` also ends when the Thruster-Pack is no longer worn.
- Clank and Giant Clank on deadly ground start again at once.

`HERO_HAS_V200_FIXES` switches all of these but the one of `THRUSTER_HOVER`, which is `HERO_HAS_HOVER_PACK_FIX`. The first
Japanese version has the fixes too, except that one.

## Bugs in the game

Kept, and marked `BUG` in the code:

- `COUNT_USE` is several statements, and in two places it stands under an `if` without braces: when the hero drowns, and
  for a hard press of Cross under water. Only the count depends on the `if`; the time and the level are always saved.
- The swing of the Swingshot compares an angle in radians with 90, so one branch never runs.

## Open questions

- What `OLD_HOVERBOARD` was. Only Kalebo III has its movement, with gravity 18 and ramps; it has no transitions.
- State 0x50 (`HERO_STATE_CLANK_80`) is handled together with `CLANK_RUN`. No C starts it.
- Ground type 6 sets a flag that nothing reads.
- That `GROUND_ICE_WATER` is ice water, and that mobys 1259 and 1368 kill by electricity.
- Fields of `struct Hero` still called `unk_...`: a few of the ship and two others. The code only sets them, always to
  the same numbers.
