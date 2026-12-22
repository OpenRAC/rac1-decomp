# Weapons: what they fire, and how it hits

Every weapon of the hero: how it is fired, how its shot flies, what it hits, how much it hurts, its ammo and its gold
version. How the hero chooses, draws and holds an item, the Wrench and the Swingshot are in
[hero_items.md](hero_items.md).

Where facts come from: **(code)** read from the C, which is what a line without a tag is; **(data)** read from the
tables of level 0, PAL v2.00; **(assumed)** a guess that fits. Nothing was tested in a running game. Lengths are in
game units, speeds in units a second, gravity in units a second squared. Times are in [ticks](README.md#words).
An angle is measured to each side of the aim.

All files are in `src/overlays/shared/`:

| File | What |
|---|---|
| [visibomb_and_pyrocitor.c](../../src/overlays/shared/visibomb_and_pyrocitor.c) | Devastator, Visibomb Gun with its missile, Blaster, Taunter, Pyrocitor, Tesla Claw |
| [trespasser_and_throwing_gloves.c](../../src/overlays/shared/trespasser_and_throwing_gloves.c) | Bomb Glove, Mine Glove, Glove of Doom, Doom Bots, the Decoy, ammo that lies around, Trespasser |
| [mine_bomb_and_debris.c](../../src/overlays/shared/mine_bomb_and_debris.c) | the bomb, the mine and the Devastator missile in flight |
| [morphoray_chicken_and_drones.c](../../src/overlays/shared/morphoray_chicken_and_drones.c) | the Blaster shot, the ball of the Glove of Doom, the chickens, RYNO and its rockets, drones, crates |
| [walloper_and_beam_effects.c](../../src/overlays/shared/walloper_and_beam_effects.c) | the beam of the Tesla Claw, Walloper, Morph-o-Ray, how a Doom Bot chooses its way |
| [nanotech_ball_and_suck_cannon.c](../../src/overlays/shared/nanotech_ball_and_suck_cannon.c) | Suck Cannon, Hydrodisplacer, nanotech balls |
| [crates_and_veldin_ship.c](../../src/overlays/shared/crates_and_veldin_ship.c) | Decoy Glove, Metal Detector |

## Prices and ammo

From `item_price_table` (data). The second price is with the Persuader. A dash means that the weapon has none.

| Weapon | Price | One ammo | Ammo from the PDA | In a pickup | Start | Most | Gold: bolts |
|---|---|---|---|---|---|---|---|
| Bomb Glove | 0 | 5 | 25 | 3 | 10 | 40 | 20000 |
| Blaster | 2500 / 1250 | 1 | 10 | 25 | 100 | 200 | 20000 |
| Pyrocitor | 2500 / 1250 | 1 | 5 | 20 | 120 | 240 | 30000 |
| Taunter | 2500 / 1250 | - | - | - | - | - | - |
| Suck Cannon | not sold | - | - | - | - | - | 10000 |
| Mine Glove | 7500 / 5000 | 5 | 15 | 5 | 25 | 50 | 10000 |
| Glove of Doom | 7500 / 5000 | 40 | 100 | 1 | 3 | 10 | 10000 |
| Walloper | 7500 / 5000 | - | - | - | - | - | - |
| Drone Device | 7500 / 5000 | 40 | 100 | 1 | 3 | 10 | - |
| Decoy Glove | 7500 / 5000 | 10 | 50 | 2 | 10 | 20 | 10000 |
| Devastator | 10000 / 7500 | 50 | 100 | 2 | 10 | 20 | 60000 |
| Visibomb Gun | 15000 / 10000 | 100 | 200 | 1 | 10 | 20 | - |
| Tesla Claw | 40000 / 30000 | 1 | 10 | 20 | 120 | 240 | 60000 |
| Morph-o-Ray | not sold | - | - | - | - | - | 20000 |
| RYNO | 150000 | 20 | 50 | 1 | 25 | 50 | - |

- A gold version also costs 4 gold bolts. `gold_weapon_purchased[ITEM_*]` says whether the hero has it. The weapon keeps
  its class; its functions read that array and choose other numbers.
- `get_ammo(-1)` and `use_ammo(-1, n)` work on the item in hand.
- Ammo that lies around is `ammo_pickup_update`, for every weapon. It falls, stays, and is taken when the hero comes
  near. When the hero stands in it and can hold no more of it, it is faint and stays where it is. Ammo that fell more
  than 2 is taken even then.

## How a hit is sent

A shot that touches a moby fills a `HitInfo` ([hit_message.h](../../include/structs/hit_message.h)) and calls
`record_moby_hit`, or passes it to a collision test that does so. A blast collects all mobys in a ball and calls
`SendRadialMessageToMobys`, which pushes each away from the middle. The moby reads the message in its own update and
subtracts `damage` from its health.

A moby keeps one message at a time, and a weaker one does not replace a stronger one. So a target that is touched and
stands in the blast of the same frame is hurt once. After a hit `MobyTargetInfo.hit_timer` lets the same source class
wait before it hurts again; for fire that is 60 ticks.

| Field | Meaning |
|---|---|
| `flags` | who sent it. A moby looks at a hit only when its own mask fits |
| `damage` | health to take away |
| `kind` | `HIT_KIND_*` in [hit_response.h](../../include/structs/hit_response.h): shot, bomb, blast, fire |
| `strength` | 1 to 3. With `kind` it chooses the row that says how the moby reacts |
| `push` | where it is pushed |

The Blaster is the exception. `ComputeHitResponse` in
[moby_ground_collision.c](../../src/overlays/shared/moby_ground_collision.c) replaces its damage by one from a table for
the weight of the moby: 1, 0.667, 0.5 and 0.5 (data).

## The numbers in one table

| Weapon | Reach | Damage | Gold version |
|---|---|---|---|
| Bomb Glove | 8.5 | 2 | thrown 11 far when aimed, wider ring |
| Blaster | aims at 20 | 0.25, or by weight as above | faster to start, longer life, bounces |
| Pyrocitor | 12 | 1, the same target at most once in 60 ticks | 16 far, 2 damage |
| Mine Glove | 4, aimed 6 | 3 in a ball of 2 | aimed 12, chases from 8, ball of 3 |
| Glove of Doom | 2.5, aimed 3.5 | 3 for each Doom Bot | bots twice as big and 1.5 times as fast |
| Walloper | about 1.6 | 3 | none |
| Decoy Glove | 2.5, aimed 3.5 | none | 8 health, explodes for 2 |
| Devastator | 70 | 3, on touch or in the blast | wide aim, follows new targets, bursts up to three times in 90 ticks |
| Visibomb Gun | as long as it flies | 6, on touch or in the blast | none |
| Tesla Claw | 15 | 2 | 3 damage, two targets |
| Suck Cannon | takes from 15 | 2 | holds 10, shots explode |
| Morph-o-Ray | 8 | 3 health a second | 4 a second, the chickens explode |
| RYNO | 80 | 3 a rocket, 7 rockets | none |
| Drone Device | 4 around the hero | 1 a drone | none |
| Taunter | 30 | none; it breaks crates | none |

## Thrown weapons

The four gloves work alike. The glove holds a finished moby in the hand (the bomb, the mine, the ball, the Decoy) as long
as there is ammo. The input code of the hero starts the throw; at a set moment of the animation the glove uses one ammo
and lets the moby go with a speed worked out for an arc to the aim point. While the player looks around with L1 or L2,
the aim is where the camera looks.

### Bomb Glove

`bomb_glove_update`, then `bomb_update` (class `BOMB_121`).

- **Aim**: the nearest target within 15 and 45 degrees, 90 when it is closer than 4. A moving target is led.
- **Flight**: gravity 11. `predict_throw_landing` works out where it comes down, and `draw_bomb_landing_marker` draws the
  mark there. The bomb goes off when it touches something, or after 300 ticks.
- **Hit**: 2 damage to what it touches. The blast also does 2: at once to all in a ball with a radius of 0.5 (1 gold),
  which then grows for 15 ticks to 2.5 (5.5 gold). A bomb that was in water for 20 ticks has no blast damage.
  It can hurt the hero after its first 10 ticks (assumed).

### Mine Glove

`mine_glove_update`, then `mine_update` (class `MINE_74`).

- **Flight**: thrown at 45 degrees with gravity 9.8. With eight others in the level, the oldest one goes.
- **Waiting**: a mine is armed once it lies on ground that does not move, or 120 ticks after the throw. On ground that
  moves it gets armed that way too; one that is still in the air bursts then. Armed, it goes after any active moby but a crate within 4 (8 gold) at up to 4 a second.
  A mine that the Taunter called looks three times as far.
- **Bursting**: when it touches something, fire included, when any active moby is within 1.5, or on a hard fall.
  While it chases, it also goes off within 0.75 of the hero, and after 600 ticks. One that finds no target lies there
  for good.
- **Hit**: 3 damage to all within 2 (3 gold), `HIT_KIND_4`.
- Under water it sinks slowly and has no blast damage. It can still hurt what it touches.

### Glove of Doom and the Doom Bots

`glove_of_doom_update`, then `doom_ball_update` (class `BOMB_230`), then `doom_bot_update` (class `DOOM_BOT`).

- **The ball**: gravity 9; each bounce keeps half the speed. It opens once it lies still, on a moby after 240 ticks at the latest. It lets out four Doom Bots, 8
  ticks apart, and waits while the level has eight. PAL v2.00 allows 20 balls at once.
- **A Doom Bot** looks for a creature within 40 (`select_doom_bot_target`). With none it follows the hero. It walks or
  runs along the ground, turns at walls and edges, and hops over gaps and up steps when `try_start_moby_hop` finds an arc
  that works. A bot that is stuck too often explodes.
- **Hit**: it explodes at its target for 3 damage to all within 1 (1.5 gold). It also explodes when it is hit
  and after 3600 ticks.
- **Gold**: ball and bots are twice as big, and the bots are 1.5 times as fast.

### Decoy Glove

`decoy_glove_update`, then `decoy_update` (classes `DECOY` and `GOLD_DECOY`).

- It throws a doll that enemies shoot at in place of the hero. It has 4 health, the gold one 8, and breaks when
  that is below 0. The hero can push it.
- On the ground it stands until it breaks. One that was thrown at a wall folds up after 30 ticks. There are at most
  six, with the one in the hand; for a seventh the oldest shrinks away. Water and lava delete it. It
  slides where the ground is steeper than 35 degrees.
- Only the gold one hurts: when hits break it, it explodes for 2 damage to all within 3.

## Guns

### Blaster

`blaster_update`, then `blaster_shot_update` (class `BLASTER_SHOT`). The name of the second comes from its homing.

- One ammo and one shot every 6 ticks while the animation runs. It starts at frame 5, the gold one at frame 4.
- `select_blaster_auto_aim_target` looks for a target within 20 and 9 degrees.
- **Flight**: 40 a second for 35 ticks (45 gold). It turns toward its target by at most 270 degrees a second. A
  trail of 16 points follows. It is gone when it is 64 from the camera.
- **Water** puts it out in 3 ticks.
- **Gold**: bounces off walls and ground up to six times, not off water, lava, ice and the like.

### Devastator

`devastator_update`, then `devastator_missile_update` (class `GOLD_DEVASTATOR_MISSILE`, for the normal one too).

- One ammo and one missile every 35 ticks. After it is drawn it needs 22 ticks.
- **Aim**: the nearest creature within 10 degrees, 50 for the gold one, or one right in front (closer than 2.5, 60
  degrees). Looking around, the player aims at anything within 70. A target stays chosen for 20 ticks. When the weapon
  finds the target by itself, only one missile follows each; more of them fly straight on.
- **Flight**: starts at a third of its speed and gets to 20 a second. Straight for 5 ticks, then it turns by at most 360
  degrees a second and aims ahead of a target that moves. It lives 300 ticks and reaches 70, or 140
  when `MobyTargetInfo.missile_speed` asks for a faster one.
- **Hit**: 3 damage to what it touches and to all within 2 (4 gold), kind blast.
- **Gold**: a burst does not end it. It looks for another target within 40. The third burst is the
  last one, but the count starts again 90 ticks after the first, so a slow one can burst more often.
- A normal missile whose time is over disappears without a blast.

### Visibomb Gun

`visibomb_update`, then `visibomb_missile_update`. The player steers the missile and sees what it sees.

- The hero must stand on firm ground that is no teleporter. Only one missile flies at a time, and shots are at least 60
  ticks apart.
- `start_visibomb_view` puts the fog of the level away and sets a green fog and short draw distances.
  `end_visibomb_view` brings the fog back and sets the draw distances to fixed numbers.
- **Flight**: 24 a second, 34 while Cross is held (data). The stick steers. In its first second it stays 0.4 above the
  ground. It ends after 3000 ticks, at the edge of the level, and with Circle, which works after 60 ticks, or when something happens to the
  hero. It has a blast only when it hits something or when Circle ends it.
- **Hit**: 6 damage to what it touches and to all within 4. It cannot hit the hero in its first 40 frames.
- After the blast the camera stays there for 100 ticks, unless it hit in its first 30.

### RYNO

`ryno_update`, then `ryno_rocket_update` (class `RYNO_ROCKET`).

- One ammo is a salvo of seven rockets, one every 9 ticks. Then the gun waits 60 ticks.
- **Aim**: `select_ryno_target` looks within 80 and 97 degrees. Each target gets as many rockets as it has health, then
  the next one is chosen, from all around within 100.
- **Flight**: 20 a second on a screw path up to 0.9 wide, for 250 ticks. A rocket aims ahead of its target.
- **Hit**: 3 damage to what it touches. There is no blast around it.
- PAL v2.00 and the Japanese version aim past creatures that stand in the way, but not through walls. In US and PAL
  v1.00 whatever is in the way counts, creatures too.

## Weapons with a steady stream

### Pyrocitor

`pyrocitor_update`. The flame is not a moby; the weapon itself does the hits.

- One ammo every 10 ticks while the button is held.
- The flame grows at 16 a second to 12 (16 gold), and stops 0.75 before a wall. New particles come every
  frame. A list of up to 15 of them, one more every fourth frame, are the ones that burn what they meet
  (`update_pyrocitor_flame_effect_slots`).
- **Hit**: 1 damage (2 gold), kind fire, to what the flame reaches.

### Tesla Claw

`tesla_claw_update` reads the button and drops targets; `update_tesla_beam` chooses them, builds the beam and hits.

- One ammo every 10 ticks. The beam is 15 long (data), for the gold one too. `TeslaClawVars.reach`, which goes to 12 or
  18, only gives its direction.
- **Aim**: targets within 45 degrees of the hero and 32 degrees of the camera (data), scored by angle and distance. One
  target, two for the gold one. Walls block it; creatures in between do not.
- It keeps a living target until it is more than 20 away, more than 120 degrees to the side or not drawn. A dead one
  holds the beam for 50 ticks more, or 5 when it had only 1 health.
- **Hit**: 2 damage (3 gold), and again after five steps of ammo. Something with 1 health at most is hit at each step.

### Morph-o-Ray

`morphoray_update`, then `morphoray_chicken_update` (class `MORPHORAY_CHICKEN`). No ammo.

- **Aim**: the target within 8 and 10 degrees (data).
- The ray counts down a copy of the target's health by 3 a second, 4 for the gold one. The real health does not
  change. The meter on the screen shows it. At 0 the enemy becomes a chicken. One with 1 health at most turns at once.
- The robot of Drek and the Snagglebeast cannot be turned. The Extermitank of Rilgar gives a skill point.
- **Chickens**: at most 20. They stand around, walk away from a hero within 5, run from one within 3, and die in
  water.
  A normal one has 1 health, a gold one 4.
  The Suck Cannon can take normal ones.
- **Gold**: the chicken grows to four times its size at once, and when it is killed it explodes for 1 damage to all within 3.

## Others

### Walloper

`walloper_update` only draws the arcs. The hit is in the movement code of the hero, state
`HERO_STATE_WALLOPER_ATTACK` in [hero_update_movement.inc](../../include/overlays/shared/hero_update_movement.inc).

- Circle turns the hero to a target within 11 and 50 degrees, and they lunge at 18 a second from tick 10 to 18. They stop
  at the edge of a drop.
- From tick 10 to 22 three balls of 0.8 are tested: in front of the hero, and 50 degrees to each side, 0.8 away and 0.55
  up. What they touch takes 3 damage, strength 3.

### Suck Cannon

`suckcannon_update`. No ammo: it fires the mobys that it took in.

- **Taking in**: holds up to 5 (10 gold). It starts to suck only when it is empty, and one press takes in mobys
  until it is full or the button is let go. It takes small enemies within 15 and 12 degrees, or 110 degrees when closer
  than 3, and pulls bolts and ammo that are in the beam and
  within 30 of the hero.
- Each class that can be taken has six hooks (`SuckHooks`) and a `SuckRecord`
  ([suck_record.h](../../include/structs/suck_record.h)). While the cannon has a moby, its update calls
  `CarriedMobyUpdate`, which turns its back to the cannon, lifts it, lets it fly in and stores it.
- **Firing**: one moby every 25 ticks while the button is held; the press that took something in must end first. It aims
  at a target within 26 degrees, and 10 to the side.
- **Flight**: 26.8 a second with the speed of the hero added, for 300 ticks. It falls, bounces and rolls. It ends when it
  is too slow, on ground steeper than 50 degrees, or 60 away from the hero.
- **Hit**: 2 damage, strength 3, kind shot.
- **Gold**: the shot explodes at a creature, or where it ends, and does 2 damage to all within 3.

### Drone Device

`replenish_hero_drones`, then `drone_update` (class `DRONE`). It is not held; choosing it in the selector uses it.

- One ammo brings the number of drones to six. They circle the hero at 1 away.
- `select_nearest_drone_target` looks within 4 of the hero, or 5.3 and 6 for two other types of moby. A drone flies to
  its target and hits it: 1 damage, strength 2. It bursts on a creature, not on the two other types.

### Taunter

`taunter_update`. No ammo, no damage.

- `apply_taunter_to_nearby_mobies` calls everything within 30 and 55 degrees: it writes the Taunter to
  `MobyTargetInfo.taunter`, and to the mines. What an enemy does then is in its own update.
- One crate within 12, chosen at random, breaks.
- The call repeats every fourth frame while the button is held, so more crates break. The rings on the screen are only drawn.

## Gadgets in these files

| Gadget | What it does |
|---|---|
| Trespasser (`trespasser_update`) | tells the lock that the button is held. The puzzle is in the class of the lock |
| Hydrodisplacer (`hydrodisplacer_update`) | on its pad, takes the water of a pool or gives it back, with a flight of the camera |
| Metal Detector (`metal_detector_update`) | in `crates_and_veldin_ship.c` |
| Swingshot (`swingshot_update`) | the hook and the cable: [hero_items.md](hero_items.md) |
| Thruster-Pack (`thruster_pack_flame_update`) | only its flames, made as class 167 |

## What enemies and other things shoot

| Shot | File | Damage |
|---|---|---|
| Blarg trooper shot (`BLARG_SHOT`) | [smoke_puff_projectiles.c](../../src/overlays/shared/smoke_puff_projectiles.c) | 1; 3 when a turret or an owner of class 255 fires it |
| Jet missile (`FIGHTER_JET_MISSILE`), of the jet the player flies | [homing_missile_and_water_sheet.c](../../src/overlays/shared/homing_missile_and_water_sheet.c) | 1 |
| Blarg ship shot, rocket 1034 | the same file | see the functions |
| Flame thrower of the Constructobots and the test dummies | [shot_tracking.c](../../src/overlays/shared/shot_tracking.c) | 1 |
| Explosive crate | `crate_update` | 2, to all within 3, and to the hero within 2 |

An explosive crate waits three seconds after a touch, then its blast grows for 20 ticks. A metal crate
breaks at once from a bomb, a missile of the Devastator, RYNO or Visibomb Gun, the Walloper or another explosive crate. The
ones with four stages (classes 507 to 510) break from fire too, and get a dent from each weaker hit.

## Differences between versions

US and PAL v1.00 differ from v2.00 in these ways:

- The Visibomb Gun does not check what the hero rides on.
- A bomb always makes all its debris; v2.00 makes less when the game is busy.
- There is no limit of 20 balls for the Glove of Doom.
- The Tesla Claw does not push upward.
- The Decoy does not break when the hero is within 1.5 in state `HERO_STATE_SLIDE`.
- Chickens that have no end time yet are not removed when the game is busy.
- The RYNO does not aim past creatures.

## Unknown

- Animation 130 of the hero, which `walloper_update` tests for, and who reads the factor that it sets.
- Whether the marks **(assumed)** above are right in the running game.
- Classes 166 and 167 have no name in `moby_class.h`. 166 is a spawner that is no weapon.
- `select_doom_bot_target` stops testing for walls after the first creature that is more than 30 away. That looks like a
  mistake.
