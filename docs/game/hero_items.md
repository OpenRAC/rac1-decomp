# The hero's items: weapons, gadgets, the Wrench and the Swingshot

How an item is chosen, drawn, used and put away, how the Wrench attacks and is thrown, and how the Swingshot works.
"The hero" is the player character, mostly Ratchet.

Where facts come from: **(code)** read from the C, which is what a line without a tag is; **(data)** read from the
tables of level 0, PAL v2.00; **(assumed)** a guess that fits. **(tested)** seen in the [running game](testing_in_game.md). Lengths are in
game units, speeds in units a second. Times are in [ticks](README.md#words). A frame is one that the game
draws, except in the parts on attacks, where it is one of the hero's animation.

| Where | What |
|---|---|
| `src/overlays/shared/hero_animation_slots.c` | item slots, switching, mobys of items, the arm animations |
| `include/overlays/shared/hero_update_transitions.inc` | Triangle: the selector and the quick swap |
| `include/overlays/shared/hero_item_input.inc` | the button of the item in hand (`process_hero_equipped_item_input`) |
| `include/overlays/shared/hero_switch_item.inc` | `hero_switch_item` |
| `src/overlays/shared/hero_steering_and_tilt.c` | throwing the Wrench, turning to a target |
| `src/overlays/shared/bolts_and_wrench.c` | `wrench_update` |
| `src/overlays/shared/hero_vehicle_and_collision.c` | which Swingshot target is taken, and how far it reaches |
| `src/overlays/shared/trespasser_and_throwing_gloves.c` | `swingshot_update`: the hook and the cable |
| `include/overlays/shared/hero_update_movement.inc` | how the hero moves on the cable |
| `src/overlays/shared/hero_gadget_use.c` | the copies for the hoverboard levels, Rilgar and Kalebo III |
| `src/overlays/shared/hero_wrench_and_grapple.c` | the copies for Aridia |
| `include/structs/hero.h`, `item_def.h`, `hero_attack.h` | `Hero`, `HeroItemSlot`, `ItemDef`, `HeroAttack` |
| `include/enums/item_id.h`, `hero_state.h` | `ITEM_*`, `HERO_STATE_*` |

## The slots

`Hero.items[7]` are the item slots. `ItemDef.slot` says where an item goes (data):

| Slot | Place | Items |
|---|---|---|
| 0 | hand | the weapons, the hand gadgets and the Wrench |
| 1 | feet | Magneboots, Grindboots. Two mobys, one for each boot |
| 2 | head | Sonic Summoner, O2 Mask, Pilot's Helmet |
| 3 | back | Heli-Pack, Thruster-Pack, Hydro-Pack. The second moby is Clank himself (`ITEM_PLAIN_PACK`, class 601), who never goes away |
| 4 | always on | Map-O-Matic, and the Bolt Grabber as the second moby |
| 5 | always on | Persuader |
| 6 | | not an item: the fields are used for dust at the feet and for the aim lock |

A slot has a state:

| State | Meaning |
|---|---|
| `HERO_ITEM_EMPTY` (0) | nothing there |
| `HERO_ITEM_READY` (2) | the item can be used. `ready_frames` counts how long, from 3 on after a switch |
| `HERO_ITEM_RELEASED` (3) | the item is being put away |

`button_mask` is the button that uses the item: Square for the Wrench, Circle for all others.

Four values of a slot are easy to mix up:

| Value | Meaning |
|---|---|
| `items[i].item_id` | what the hero has there now |
| `selected_item[i]` | what comes next, after the old item is gone |
| `pending_item[i]` | a wish: some code wants this item there. It is taken up when the slot may change |
| `chosen_items[i]` | what the player chose last. It is saved. The O2 Mask and the Hydro-Pack do not change it when the place asks for them; boots do. For slot 0 it is the weapon to go back to after the Wrench |

## Choosing an item

`hero_switch_item(i)` runs each frame for each slot and looks at all that can change it. For slot 0:

- **Square** takes the Wrench. The game does the same (`force_wrench`) where items are not allowed.
- **Circle** takes the last weapon back.
- **Triangle held** opens the selector: eight places (`quick_select_items`), picked with the right stick or the D-pad.
  Letting go sets `pending_item[0]`. It does not open while the Wrench flies, while a timed HUD shows, or where items
  are locked.
- **Triangle twice**, short and let go within 20 ticks of each other, takes `quick_swap_item`, the weapon before this
  one. With the Wrench in hand it takes the last weapon.
- The menus, the vendor and picking up a new item set `pending_item` too.
- The Hologuise is an item that is put on: it plays a sound and changes who the player is. That works only in the states
  that `Hero_CanUseGadget` allows. The change comes when `vehicle_toggle_timer` runs out; if the hero wears it at that
  time, it comes off instead.

The place can ask for an item. The old one goes to `saved_item[i]` and comes back later, when `restore_item[i]` is set:

| Where | Item |
|---|---|
| on magnet ground | Magneboots |
| on a grind rail | Grindboots |
| under water, or in the updraft of a vent | O2 Mask |
| in the water or at its surface | Hydro-Pack, no boots |

`ITEM_TAKE_OFF` in `saved_item` or `pending_item` stands for an empty slot.

A slot does not change while its `timer` runs (each attack with the Wrench sets it) or while `switch_lock` is 2: the
Wrench flies, or the Suck Cannon or the RYNO fires. With `switch_lock` 1 the timer starts again each time.

## Drawing it and putting it away

`update_hero_equipped_items` runs each frame. It first sets what is not allowed now, then calls the steps in this
order:

1. `spawn_hero_item_mobies` makes the moby of each slot that has none.
2. `update_hero_item_mobys` puts the mobys on the hero's joints.
3. `animate_hero_slot4_and_slot5_visuals` and `update_hero_and_equipped_item_glows` do the moving parts and the light.
4. `hero_update_items` switches slots, and runs the update function of each item's moby. Items are updated from here, so
   that it happens after the hero moved.

One change of the item in the hand:

1. `hero_switch_item` writes `selected_item`, sets the slot to `HERO_ITEM_RELEASED`, blends the old moby to its
   sequence 2 and lets the arm animations fade out.
2. `hero_update_items` calls `clear_hero_item_slot`, at once for the hand and the feet; the head and the back first
   finish that sequence. The moby ran once more with the slot at `HERO_ITEM_RELEASED`, to end its effects, and is now
   deleted.
3. `spawn_hero_item_mobies` makes the new moby, for the hand only after two more frames. It starts with sequence 0 and
   goes on to 1 when that is over (assumed: comes out, is held). The Wrench starts with 1.
4. The guns and the big tools are held up for 70 ticks, and the heavy ones bend the hero for as long.

### Where the moby sits

`ItemDef.joint` is a joint of the hero, with its matrix in `hero_joint_world_matrices`. Three ways:

- **Worn** items (gloves, headgear, boots) get a pose from the hero's own joints, so they bend with the body.
- Items with `ItemDef.hands` 1 or 2 go through `update_hero_item_rotation_from_history`. It averages the rotations of
  the last frames, to keep the item steady while the arm moves: 5 frames in a run, 11 else, 14 on the hoverboard.
- All others sit on their joint as it is. A thrown item (`thrown`) is not placed at all.

## Using an item

The item input function reads the button of the item in hand. The shared one is `process_hero_equipped_item_input`;
Novalis, Aridia and the hoverboard levels have a copy each, from the same text. It checks that slot 0 is ready, that
items are not locked (the Wrench in magnet boots and the launcher on the hoverboard work all the same) and that the
player is Ratchet, and then has a case for each item, with its own list of states it works in. Guns without a case read
the button in the update function of their own moby.

| Item | What the button does |
|---|---|
| Gloves (Bomb, Mine, Doom), Decoy, Drone Device | a throw with the whole body when the hero stands, crouches or barely moves, else with the arm only |
| Blaster | shoots as long as the button is held. Empty, it clicks |
| Morph-o-Ray | starts its animation |
| Walloper | `HERO_STATE_WALLOPER_ATTACK` |
| Swingshot | see below |
| Hologuise | puts it on |
| PDA | opens the vendor |
| Rocket launcher on the hoverboard (`ITEM_DEVASTATOR_36`) | fires a rocket; the hero has 3 at most |

Whatever the item, R1 pressed twice starts the hover of the Thruster-Pack.

### The animation

`start_equipped_item_animation` starts it. `ItemDef` has three hero animations: `idle_anim`, `move_anim` and
`crouch_anim`.

- A hero who stands still plays `idle_anim` with the whole body, unless a wall is right in front of the item.
- A hero who moves keeps running, and `move_anim` plays over it on the joints of the arm. Each hand has its own, in
  `held_item_anim_blend[0]` and `[1]`. When a standing hero starts to run in the middle of an animation with
  `anim_held`, it changes to this (`create_missing_hero_item_slot_animations`).
- With `anim_held` it goes on until the button is let go or the ammo is gone. Else it plays once.

While an item is only held, `update_hero_item_slot_blends` keeps the arm in step with the hero, for one or for
two hands. Those animations are in `hand_anim_slot[0]` and `[1]`.

## The Wrench

### Attacks

An attack is a row of `attack_records` (`HeroAttack`). The frames are of the hero's animation (data):

| Row | Attack | Hits in frames | `buffer_frame` |
|---|---|---|---|
| 0, 1, 2 | the three swings of the combo | 17 to 23, 8 to 13, 12 to 16 | 19, 7, 16 |
| 3 | crouch swing, and the throw | none; the flying Wrench hits | 83 |
| 4 | slam | 1 to 28 | 32 |
| 5, 6 | the two swings in magnet boots | 18 to 22, 8 to 13 | |
| 7, 8 | Clank | | |

- **Combo**: Square on the ground. A press after `buffer_frame` of a swing starts the next one at its `next_frame`.
  The later in the swing, the older the press may be: two ticks for each frame after `buffer_frame`, 1 to 15. The hero
  turns to a target within 5 units and 45 degrees, and steps toward it.
- **Slam**: Square in the air, more than 0.57 above the ground on the way down, or 0.1 on the way up. Lower, it is a
  normal swing. It aims within 8 units and 60 degrees
  and does 2 damage. All other hits do 1.
- **Crouch swing**: Square with R1 or R2 held. It swings around, and throws the Wrench at frame 33.

`wrench_update` finds what is hit, in state `WRENCH_IN_HAND`. In the frames of the table it tests the area that the line
from handle to tip went through since the last frame, and a ball near the tip (radius 0.35; 0.47 for a slam, 0.7 on a
rail). `wrench_hit_latch` allows one sound and spark for each swing. Something too hard makes the hero bounce back
(`HERO_STATE_ATTACK_BOUNCE`).

When the hands are needed (water, ledges, the hoverboard) `hide_wrench` is set: the Wrench folds up (sequences 15, 16)
and unfolds later (14).

### The throw

`launch_hero_wrench` throws it along the way the hero faces. While the player looks around (`HERO_STATE_LOOK`, after 20
ticks) it goes to the point in the middle of the picture instead, without the swing of the body.

1. `WRENCH_FLIES`: starts at 23 a second and slows down until it stops. It keeps about half a unit above the ground.
2. `WRENCH_RETURNS`: comes back faster and faster, to where the hand is now. A wall on the way out also starts this, at
   half the speed. It brings bolts and ammo within 2.7 with it.
3. It is caught: `WRENCH_IN_HAND`. The hero repeats frames 6 to 21 of the swing until then, and 4 ticks before it
   arrives goes on to frame 26, the catch.

While it flies, `items[0].thrown` is 1 and `items[0].switch_lock` is 2, so no other item can be taken. It hits with a
ball of 0.4 at both ends and does 1 damage.

## The Swingshot

There are two kinds of target, with their settings in `SwingTargetVars` (`include/pvars/swing_target.h`):

| | Pull target | Swing target |
|---|---|---|
| Class | `SWINGSHOT_VERSATARGET` | `SWINGSHOT_SWINGING_VERSATARGET` |
| Picked by (`src/overlays/shared/hero_vehicle_and_collision.c`) | `select_hero_grapple_target` | `select_hero_grapple_swing_target` |
| `toggled` | works when it is 0 | works when it is not 0 |
| Reach | 30, or `max_range` when that is not 0; at least 4 away | 16, or `max_range` when that is not 0 |
| Angle to the side | 30 degrees | 45 degrees; more just after a swing, 5 while looking around |

The reach is the local variable `max_range`, set to 30 in the first function and to 16 in the second. To change it, change
both numbers; all levels use these two functions, but Novalis, which has none. A target whose own `max_range` (a field of its `SwingTargetVars`, from the level file) is not 0 keeps that
reach. Another number no longer matches the retail game, so such a change is for a mod or a port and not for this
repository.

Both need a free line of sight. Of several, the one with the lowest score counts: the distance, more to the side, and 10
more when it is not in the picture. When both kinds are there the lower score wins
(`swing_target_dist`, `grapple_target_dist`). While the player looks around, green
arrows show the target.

Circle shoots. A press counts for 5 ticks, 8 in the air. Holding it works too, once the Swingshot is out for more than
15 ticks.

### Pull

1. `HERO_STATE_GRAPPLE_SHOOT`: the hero stops and turns. The hook flies at 24 a second, or 48 when the hero was
   in the air and is more than 2 above the ground. Something in the way ends it.
2. The hook holds, and the cable gets straight. If Circle is not held any more now, or the target is within 3.5, the
   hook lets go.
3. `HERO_STATE_GRAPPLE_PULL`: the cable pulls the hero, faster up to 27 a second. They brake so that they stop
   1.9 before the target. When `hangs_after` is set it is `HERO_STATE_GRAPPLE_HANG` instead: the hero hangs
   on the cable.
4. Letting go ends it in a fall.

### Swing

1. `HERO_STATE_GRAPPLE_SWING`: the hook arrives after 7 ticks, or 5 when the Swingshot was only just taken out.
2. When the cable is straight `swing_hooked` is set and the hero hangs on it. The length goes to that of the target
   with a spring. At first they are pushed up to 14 a second, along `swing_yaw`.
3. After 40 ticks the stick pushes too, while the hero is below the target. `max_speed` is the limit.
4. Letting go, after 10 ticks at the earliest, gives `HERO_STATE_GRAPPLE_SWING_FALL`. The next target can be taken from
   there, with wider angles.

`fixed_direction` makes the hero swing along the direction of the target. A bug in the original compares the angle in
radians with 90, so it never turns the direction around: a hero who comes from the other side is turned to face
the direction of the target.

After both, the hook comes back at 80 a second.

## Unknown

- The meaning of `ItemDef.unk_20`. A switch sets it to 32 and no code reads it.

The "plain pack" is the model of Clank on the back of the hero; the three packs are only the parts that he folds out
(data: the models). Without Clank it is there too, but hidden.

Two animations of the hero that no code starts (data: drawn from level 0): 90 is a hurt idle in which he wipes his
head, 2.9 seconds; 130 is an idle in which he looks round and waves an arm, 5.7 seconds.


