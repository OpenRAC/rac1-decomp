# How the hero moves

The movement and animation of the hero on foot, in water and on ledges: from the stick to the pose on the screen. The
states, the forms and what each level has are in [hero.md](hero.md).
Code: `src/overlays/shared/hero_*.c`. The record of everything about the hero is `Hero` (`include/structs/hero.h`,
the global `g_hero`); numbers that these files share are in `include/enums/hero_motion.h`.

Where facts come from: **(code)** read from the C, and this holds for all that has no mark; **(data)** read from the
level data of PAL v2.00; **(assumed)** a guess that fits. **(tested)** seen in the [running game](testing_in_game.md).

## Words

- **Body**: who the player is, `vehicle_mode`: `HERO_AS_RATCHET`, `_CLANK`, `_GIANT_CLANK` or `_HOLOGUISE`.
- **State**: what they do, `state.current` (`HERO_STATE_*`). `HeroEnterMoveState` starts one.
- **Mode**: a group of states that move alike, `state.control_mode` (`HERO_MODE_*`).
- **Units**: Ratchet's collision capsule goes from 0.25 to 1.25 over his feet when he stands. Speeds in the code are per frame:
  `g_frame_time * X` is X units a second, and `g_frame_time_sq * X` is X units a second, each second.
- **Ticks**: times are in [ticks](README.md#words), `scale_ticks(n)` in the code: 1/60 second each.

## Where things are

| File | What is in it |
|---|---|
| `hero_animation_slots.c` | `hero_update`, the stick, turning, speed, collision, the ground under the hero |
| `hero_steering_and_tilt.c` | Speed and turning of each state, leaning into a turn, tilting to the ground, sliding |
| `hero_mapped_animations.c` | Playing animations, "which way is up", moving along with platforms |
| `hero_idle_and_animation.c` | The whole frame, the joints on top of the animation, looks and effects, walls and ledges |
| `hero_vehicle_and_collision.c` | Probes and timers, `HeroEnterMoveState`, water, Swingshot targets |
| `hero_high_jump_input.c` | Idle moves, what follows a move, Cross while crouched |
| `hero_update_ground_material.c` | Novalis' copies (`l01_`): no Clank to play as |
| `hero_update_ledge_grab.c` | Blarg's copies (`l06_`): Clank, but not Giant Clank |
| `hero_update_bone_attachment.c` | Quartu's copies (`l15_`): Giant Clank, but not Clank |
| `hero_move_impulse.c`, `hero_frame_update.c`, `hero_knockback_voice.c` | Two copies of Hoven, one of Kerwan, one of Batalia |
| `include/overlays/shared/hero_*.inc` | The text of every function that has copies, one for all levels ([hero.md](hero.md#one-source-many-levels)) |

The names of the files come from one function in each and say little about the rest.

## One frame

`coordinate_hero_frame_update` runs it for Ratchet. In short, with what belongs to moving; [hero.md](hero.md#one-frame) has
the same frame with all that happens to the state:

1. Outside the map (x or y below 2 or above 1022) the screen fades to black and the hero starts again; nothing else
   happens in that frame. A hero lower than 1 unit starts again too (`update_hero_timers_and_reach_state`).
2. `advance_hero_animation` moves the animation on.
3. `hero_update` reads the stick, sets speed and heading for the state, moves the hero, and counts all timers.
4. The ground acts on them, and `check_ledge_grab` and the rail probe look for something to hold.
5. `hero_update_transitions` changes the state.
6. The joints get their targets (head, feet, tail, arms), and ease to them.
7. The mobys of the hero and of the items go to their new places; then colours, glows, help and cheat codes.

The other bodies go through `update_hero_in_vehicle_mode`, which has fewer joints and more glow.

## Steering

- The stick wins over the D-pad unless it is nearer to its centre than 0.25.
- `stick_target` turns the stick into `move_yaw`, as seen from the camera, and `target_speed`. It can snap to straight,
  to 4 or to 8 directions.
- `turn_to` turns the hero to `move_yaw` with a spring. Running that is up to 570 degrees a second, by how far the stick
  is pushed; with a gun in use 250.
- There are two steps, walking and running (`hero_speed_steps`): 0.9 and 5.7 units a second (data). Wading is a fifth
  slower. `speed_step` eases to the wanted speed. The animation plays as fast as the feet need, and changes between walk
  and run with the same foot in front.
- In the air `steer_hero_planar_velocity` pulls the velocity to where the stick points. Turning back is up to three times
  faster than speeding up.

`hero_move_state_velocity` picks what happens for each state.

## Ground and slopes

`update_hero_ground_contact_and_surface_slopes` sends a ray down through the hero.

- They touch the ground when it is less than 0.02 away, and stand on it when it is no steeper than 50 degrees. With the
  Magneboots, or on a hoverboard, the slope does not count.
- `air_frames` counts since they last stood, `frames_off_ground` since they last touched, `grounded_frames` how long they
  have stood.
- The ground has a type (`GROUND_*`), which `apply_hero_ground_effects` turns into flags and
  states: water, ice, magnet, quicksand, deadly and so on.
- On ground they slide on the stick only pulls, toward 5.9 units a second at most. The slope pushes downhill, more where it is steeper
  (`update_hero_planar_movement_velocity`).
- A wall is steeper than 50 degrees. Two rays look for one ahead, and the speed into it is taken out, so that the hero
  slides along it.
- `update_hero_attachment` carries the hero along with a platform. After a jump off it they keep its speed for a while.

## Which way is up

`gravity_mode` is one of three: straight down, into the ground (Magneboots on a magnet wall), or to a point. Functions
with `gravity_` in the name work in that frame: `gravity_z` is "how far up, as the hero sees it".

`update_hero_tilt` stands the hero upright with a spring, or square on the ground when gravity can change. In the air
they then turn around their middle, 0.8 up, not around the feet.

## Joints on top of the animation

An animation gives the pose; then up to 31 records (`HeroEase` in `hero_joint_eases`) each turn, move or scale one
joint more. A target counts for one frame only: whoever wants the joint turned sets it again each frame, or it eases
back. So nothing has to clean up after itself.

- **Turns**: neck and head look into the turn, the body leans in, the tail swings out
  (`adjust_hero_pose_targets_from_motion`).
- **Looking**: the head follows the moby that asks for it most (`update_hero_target_tracking`), looks down at an edge with
  a deep drop, or somewhere at random.
- **Feet**: each foot is put flat on the ground under it, up to 0.4 higher or lower.
- **Arms**: the item in the hand is lifted when a wall is near.

## Jumping

The buttons for each jump and what else it needs are in [hero.md](hero.md#jumps). `HeroEnterMoveState` sets the heights. The first number is for a tap, the second for holding Cross; both are what the
push at the start is made for, not measured.

| State | Height | When |
|---|---|---|
| `HERO_STATE_JUMP` | 1.47 to 2.62 | Cross |
| `HERO_STATE_HIGH_JUMP` | 3.25 | Cross with R1 or R2 held, right after the stick was pushed |
| `HERO_STATE_WALL_JUMP` | 3.35 | Cross while `wall_jump_window` runs |
| `HERO_STATE_LEDGE_JUMP` | 2.05 | Cross while hanging |

- **High jump**: the push of the stick and Cross may be 12 ticks apart. It does not work with the stick pointing the way
  the hero faces (`get_hero_high_jump_input_window_frames`).
- **Wall jump**: `probe_hero_airborne_wall_contact` looks for a wall steeper than 75 degrees, within 50 degrees of straight
  ahead. The window is 6 ticks, 7 after another wall jump. The next wall must face the other way (170 degrees).
- `predict_hero_trajectory_intercept_time` tells in how many frames the hero lands, so that the animation can be timed.

## Ledges

`check_ledge_grab` runs while the hero falls or is late in a jump. It looks where they will be in 2 ticks.

1. Rays down look for a flat top (within 20 degrees) at the height of the hands. Some ground types, water, and mobys that
   do not allow it are left out.
2. Nothing may be in the way, and the top must be at least 1.8 over the ground under the hero.
3. Rays forward find the front of the ledge. The hero must face it within 65 degrees.
4. The hero hangs 0.45 in front of the edge and 1.43 below it (for Ratchet).

While hanging (`HERO_STATE_LEDGE_HANG`): the stick to a side moves along, 0.3 at a time, as long as the ledge goes on.
Cross jumps up. R1, R2, or Cross with the stick pulled back lets go, and for 10 ticks no ledge is looked for.

## Standing still

- `hero_idle_sequence` picks the animation: hurt (one health left), on ice, holding the item, or the normal one.
- `pick_idle_fidget` starts a small extra now and then, from the five rows of `idle_fidgets`. Two are common; one only
  comes in the open on Hoven; one is for one health left; one never comes (data).
- Meanwhile the hero blinks, looks around and moves the tail, each with its own random clock.

## Animations that go together

The hero's moby plays the animation, and others follow it (`hero_mapped_animations.c`):

- the pack on the back, through a table of its own; where it has nothing for what the hero does, it folds up;
- the linked moby, which is the hoverboard, through pairs of numbers (`Hero.linked_anims`). Only on levels that have one: in
  the shared copy the link is always empty.

`set_hero_animation(anim, frame, blend)` starts one. `blend` is the time of the change, or a curve when it is negative.
The pose of that moment is kept as a frame of its own, so a new animation can start in the middle of a blend.
`hero_queue_sequence` repeats some frames of an animation, which holds a pose.

## Being hit

`hero_check_damage` looks for a `HitMessage` for the hero's moby. It does nothing while they are hurt, dying, riding, or
still invulnerable.

- The push is the one of the message; or away from the sender; or backwards.
- `hero_knockback` makes it 5.7 units a second along the ground and 2.4 up. On magnet ground it is 1.7 up and nothing
  along the ground, so that nobody is thrown off a wall.
- A message may be marked (`HIT_PUSH_MARK`): then those numbers multiply its push.
- The state is `HERO_STATE_HURT`, or its own one in water, on a hoverboard and in the Hologuise. A few enemies kill at
  once.

## Bugs and leftovers

Most have a `BUG:` note in the code.

- `update_hero_target_tracking`: a near moby with a low priority can win over one with a high priority.
- `emit_hero_surface_effect_burst`: drops of a splash start a little off, as x is used where y should be.
- `predict_hero_trajectory_z`: with other gravity the height is a rough guess.
- `predict_hero_trajectory_intercept_time`: with other gravity the search ray hardly bends, as gravity counts twice.
- `lift_hero_arms_near_wall`: the longer reach for a wall that is already near is never used.
- `emit_hero_periodic_surface_effect` should return a number and returns none.
- `update_hero_moby_probed_height_bounds`: two of the four corners of the shadow are the same (data).

## Not known

- All of the seven joints that move in the blink. 16 and 17 are the cheeks, 19 and 20 the pupils (data: the model). 18
  and 21 have no points of the model of their own, and 15 was not made out.

`initialize_hero` also reads some item ids and never uses them (code).
