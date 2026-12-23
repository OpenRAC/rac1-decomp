# A tour: from a button to the picture

You press Cross, and Ratchet jumps. This page follows that press through the real code, one stop at a time. It is the
best first page for somebody who wants to read the code: after it you know how a frame works, and which file to open.

Keep the files open next to it. All paths are in the repository, and every function can be found with
`git grep -n NAME -- src include`. The numbers are for 60 Hz; `scale_ticks(5)` in the code means 5 frames there and 4 at
50 Hz ([why](gameplay.md#frames-and-time)). Everything here was read from the C.

## Before we start: three words

- **Moby:** any object of the game. Ratchet is one, and so are a crate, an enemy and a bolt.
- **`g_hero`:** the one big record of the hero (`include/structs/hero.h`): place, speed, state, items.
- **State:** what the hero does now, `g_hero.state.current`: standing, running, jumping (`enum HeroStateId`).

The other words are in the [list of words](README.md#words).

## Stop 1: the loop

**Open** `src/overlays/shared/level_runtime_and_menus.c`, `run_level_main_loop`.

Every level runs in this `while`. One round is one frame. In normal play three calls do the work:

```c
case GAME_MODE_PLAY:
    UpdatePadL00();        /* stop 2: read the controller */
    update_play_frame();   /* stops 3 to 7: move everything */
    draw_play_frame();     /* stop 8: write the list of what to draw */
```

The other `case` lines are the menu, the cutscenes, the vendor and so on. Each has its own update and its own drawing,
in the same shape.

## Stop 2: the controller

**Open** `src/game/system/pad.c`, `poll_pad_device_state`.

It fills `g_controller_state`. The part we need is `pressed`: the buttons that went down in this frame. It is also
written to a small history of the last 30 frames (`hist_btn`). That history is why the game feels kind: code can ask "was
Cross pressed a moment ago?" and not only "is it pressed now?".

The controller changes nothing in the game by itself. It only writes down what the player did.

## Stop 3: who goes first

**Open** `src/overlays/shared/cutscene_and_movie_playback.c`, `update_play_frame`.

Its first half looks for things that stop the game, such as Start for the menu. If there are none, it runs all parts of
the game, always in this order:

1. all mobys: `UPDATE_MOBYS()`. Each class of object has its own update function, and it is called here, once for each
   object;
2. the hero: `coordinate_hero_frame_update()`;
3. the particles, the camera, the sound, the lights and the HUD.

The order matters. An enemy sees Ratchet as of the last frame, and the camera sees both where they are now.

## Stop 4: the hero's frame

**Open** `include/overlays/shared/hero_frame.inc`. This is the body of `coordinate_hero_frame_update`. It is in a file of
its own because many levels have a copy ([why](hero.md#one-source-many-levels)).

Two calls matter for us, and they come in this order:

- `hero_update()` **moves** the hero, by the state they are in;
- `hero_update_transitions()` **chooses** the next state.

So a new state first moves the hero in the next frame.

## Stop 5: Cross becomes a jump

**Open** `include/overlays/shared/hero_update_transitions.inc` and look for `case HERO_STATE_IDLE:`.

Ratchet stands still, so this `case` runs. Near its middle:

```c
if (try_start_hero_jump(buffer, 0)) {
    break;
}
```

`try_start_hero_jump` (`src/overlays/shared/hero_vehicle_and_collision.c`) looks in the history of stop 2. `buffer` is
mostly 7 frames: so a press that came a little too early, for example just before landing, still counts. With R1 or R2 held
and a flick of the stick it starts `HERO_STATE_HIGH_JUMP`. For us it calls:

```c
HeroEnterMoveState(HERO_STATE_JUMP, 1);
```

## Stop 6: the jump begins

**Open** `include/overlays/shared/hero_enter_state.inc` and look for `case HERO_STATE_JUMP:`. This is the body of
`HeroEnterMoveState`, which every change of state goes through.

All kinds of jump start in this one place. The only thing that differs is the numbers. For the plain jump:

| Field | Value | Meaning |
|---|---|---|
| `takeoff_frame` | 5 frames | the hero crouches first, then leaves the ground |
| `jump_height_start` | 1.47 | how high a short tap goes |
| `jump_height_max` | 2.62 | the limit when Cross is held |
| `jump_rise_frames` | 15 frames | how long holding Cross still helps |
| `can_double_jump` | 1 | a second press in the air counts |

To know how another jump differs, read the other branches here. That is most of what there is to know about it.

## Stop 7: up in the air

The next frame. **Open** `include/overlays/shared/hero_update_movement.inc` and look for the comment
`Every jump: steering in the air`.

The first part of the `case` turns and steers by the stick. At its end it calls `hero_integrate_velocity`
(`src/overlays/shared/hero_animation_slots.c`), which does the up and down. As long as `state_timer` is below
`takeoff_frame` the hero stays on the ground. Then they get one push, just strong enough for `jump_height`, and gravity
takes a little of the speed away in every frame. While Cross is held in the first frames, more push is added. When the
speed upwards is gone, `past_jump_apex` becomes 1 and gravity gets a little stronger, so the way down is faster than the
way up.

The rest of `hero_update` then moves the hero through the level: `update_hero_motion_and_collision_probes` stops them at
walls and finds the ground.

At the end of the hero's frame `update_hero_moby` copies the place from `g_hero` to the moby of the hero. From here on Ratchet is an
object like all others, and the code that draws does not need to know about jumps.

## Stop 8: the drawing list

**Open** `src/game/render/draw.c`, `draw_whole_frame`. A level has its own copy of this function with the same steps.

Nothing is drawn on the screen here. The function writes a long list of orders, the packet: the sky, the ground, the
mobys (`DrawMobys`), the particles, and last the HUD. `g_render_packet_cursor` is where the next order goes.

What a model looks like when it is drawn is worked out by the vector units of the PS2, in small programs of their own.
Those are not C ([what is not C](architecture.md#4-what-is-not-c)).

## Stop 9: the picture

Back in `run_level_main_loop`, at the top of the next round:

```c
VU1_sendChain();   /* sends the list of the last frame */
VU1_swapChain();   /* and starts a new one */
```

The graphics chip draws the last frame while the CPU already works on the next. That is why the picture is always one
frame late, and why the PS2 can do so much in a frame.

If a frame took too long, the loop runs `update_play_frame` once more without drawing. The game then keeps its speed and
only the picture skips.

## All in one table

| Frame | What happens |
|---|---|
| 0 | Cross goes down; `pressed` has it; the state becomes `HERO_STATE_JUMP` |
| the next 5 or so | the hero crouches; the animation has begun |
| then | the hero leaves the ground |
| every one of them | the picture of it is sent one frame later |

## Where to go now

| You want to know | Go to |
|---|---|
| the other states and moves | [hero.md](hero.md), [hero_motion.md](hero_motion.md) |
| how an enemy works | [mobys.md](mobys.md), then the page of a level, for example [novalis.md](novalis.md) |
| how the camera follows | [camera.md](camera.md) |
| more about the packet | [render.md](render.md) |
| why some code looks strange | [conventions.md](conventions.md) |
| how to change something | [building.md](../build/building.md) and [workflow.md](../contributing/workflow.md) |

Good places to read first, as they are short and complete: `try_start_hero_jump`, `update_visible_resident_objects`
(`src/game/moby/mobyutil.c`, the loop over all objects) and `VU1_sendChain` (`src/game/render/vuchain.c`).
