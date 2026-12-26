# The Alien Queen and the alien snappers

The boss of Blarg Station (level 6), the crabs that are all over the level, and what belongs to the fight. Code: `src/overlays/l06_blarg/hangar_door_and_gas_vents.c`, where the vars structs and the state enums are. The rest of the level is in [blarg_station.md](blarg_station.md).

Facts carry a tag. (seen in game code): read in the C. (measured): read from the PAL level data. (assumed): not proven. Times are for 60 frames a second. (tested): seen in the [running game](testing_in_game.md).

| Object | Class | Update function | Placed |
|---|---|---|---|
| Alien Queen | 1051 | `alien_queen_update` | 1 |
| Alien snapper | 1048 | `alien_snapper_update` | 27, 2 of them hers |
| Frog | 827 | `frog_update` (shared file) | 12 of them hers |
| Bridge panel | 367 | `bridge_panel_update` | 8, 5 of them move in the fight |

## The fight

She has 30 health. The meter on screen shows it times 16.

1. **Wait.** She hangs hidden 17.5 units above the arena. When Ratchet is a possible target the picture goes black. Clank does not start the fight.
2. **Entry.** Both iris doors close, the bridge panels slide away, and she falls in and roars. The camera goes from before her to behind the hero.
3. **Chase.** She chases for 20 seconds, then circles for 6, roars, and starts again. She goes on with this after each stage below.
4. **20 health: the frogs.** Black picture, a scene in which she roars, and her frogs fall into the arena. She circles, across from the hero, until all frogs are dead for good. A frog that died comes back while it has lives left.
5. **10 health: the snappers.** The same with two snappers, and the hero is put back to their place.
6. **Death.** She dies when her health is gone. She breaks into seven pieces. The door to Fred opens and the bridge panels come back. The door by which the hero came in opens in the next scene, and then she is deleted.

While a stage change is under way her health cannot fall below 20 or 10, so no hit can skip a stage. After it she has 19.9 or 9.9, so that rounding cannot start the same stage again (assumed).

`fade_timer` has two uses. With `fades_out` set it counts down the ticks until the scene starts: 30 for a stage, 10 for the entry, and the picture goes black in the last 10. Without it, it counts up to 10 while the picture comes back, and a stage can only start when that is over. A bug of the game: the way back divides by 10 at every frame rate, but the timer goes to 8 at 50 frames a second, so the level ends at 0.2 there (seen in game code).

### Attack

In a chase she turns to her target. Farther than her attack range she walks to it, nearer than her back-off range she walks back. In range and facing it she winds up and bites. The bite hurts at seven joints, from animation frame 1 to 8. When her target is gone she goes home.

### Hits

| Weapon | Damage |
|---|---|
| Blaster | times 0.666 |
| Pyrocitor, bombs, an exploding frog | times 1.5 |
| others | as they are |

She cannot be hurt in the two scenes and while she dies. A hit never throws her. The Morph-o-Ray can change her: then she skips her death animation, and there is no skill point.

The skill point is for a fight without any other item than the wrench: holding Circle with another item in the first slot spoils it.

### Afterwards

She is gone on later visits when `gSpecialItems[35]` is set and the hero does not have the Grindboots. With the Grindboots she is there again (tested: she waits in state 1). Why is not known; it gives a second chance for the skill point, which needs the wrench only (assumed).

### Versions

In the US and PAL v1.00 versions she tests her target in every frame of the first wait, also while the picture goes black. If the target is lost then, the fight waits in the black picture until there is one again. The later PAL version and the JP version test it only before (seen in game code).

### States (`QUEEN_*`)

SETUP, WAITS, FALLS_IN, CALLS_FROGS, FROG_STAGE, CALLS_SNAPPERS, SNAPPER_STAGE, STANDS, CHASES, WINDS_UP, BITES, ROARS, CIRCLES, GOES_HOME, DIES, DEAD. `Moby.command` is the state after a bite or a roar.

### Vars (`struct AlienQueenVars`)

| Offset | Field |
|---|---|
| 0x000 to 0x070 | blocks for other code: target info, color of a hit, target (TargetLock) |
| 0x0C0 | home |
| 0x0D0, 0x0DC | middle of the arena, and how far from it she circles |
| 0x0E0, 0x0E8 | turn velocity, speed |
| 0x0EC | path that is the border of the arena |
| 0x0F0, 0x0F4 | groups of the frogs and the snappers |
| 0x0F8 | cuboid of the hero: their place in the scenes, and where they start again after her death |
| 0x0FC, 0x100 | the door by which they come in, the door to Fred |
| 0x104 | group of the bridge panels |
| 0x108 | path that the hero cannot leave in the fight, -1 none |
| 0x10C, 0x110 | HUD element, value of the meter |
| 0x114 | number of points of the border; during the entry the path itself has 0, so that it holds nobody |
| 0x118, 0x11C | camera blend and its velocity |
| 0x120, 0x12C | timer, timer of the black picture |
| 0x128 | glow |
| 0x130 | the joint that is made bigger |
| 0x170, 0x174 | a stage change is under way, and the health she keeps in it |
| 0x178 | another item than the wrench was used |

## Alien snapper

A crab with 4 health. The code lets it sleep until the hero stands before it or touches it. Then its whole group wakes: the first one in the next frame, each other one after a random time of up to 20 frames. In the retail level none sleeps like that: all are awake from the start, hide or stand guard (measured). It chases, bites, and never leaves the border of its path. The members of a group go for free sides of the target, so they come from all around.

Other ways to start (seen in game code):

- One that hides cannot be hurt. When the hero enters its cuboid it jumps to another cuboid, which is its home from then on.
- One that is awake from the start wakes in the first frames of the level and stands at its home.
- A guard stands still, turns to the hero and bites when they are within 4 units. No hit throws it. The level has one (measured).

The Taunter calls the snappers for 3 to 4 seconds. Then they also come to where they cannot reach it, and stand at the border.

A hit throws it back, then it backs off for half a second and bites. If it lands outside its border it is deleted. For the Alien Queen that counts as dead, but it gives no bolts and is there again on the next visit, because only a kill is recorded (seen in game code). Snappers do not hurt each other, but while they walk they hurt other mobys that stand in their way (not the hero). The gas of a vent hurts them too, whether the hero wears his mask or not.

States (`SNAPPER_*`): SETUP, SLEEPS, WAKES, HIDES, LEAVES_HIDING, JUMPS, AT_HOME, SEES_TARGET, CHASES, FOLLOWS_TAUNTER, AT_BORDER, BITES, GOES_HOME, BACKS_OFF, THROWN, GUARDS, GUARD_BITES, DIES. State 18 (`MOBY_STATE_ASLEEP`) is not its own and has nothing to do with SLEEPS: `moby_group_sleep` hides a whole group with it, and `moby_group_wake` brings the group back at SETUP.

| Offset | Field (`struct SnapperVars`) |
|---|---|
| 0x000 to 0x120 | blocks: target info, color of a hit, Knockback, MobyWalk, TargetLock |
| 0x170 | home |
| 0x190 | turn velocity |
| 0x194, 0x198 | a random angle that nothing reads, and its limit |
| 0x1A0, 0x1A4 | search range, walk speed per second |
| 0x1A8, 0x1AC | timer, time that it still follows the Taunter |
| 0x1B0 | path that is its border |
| 0x1B4 | awake from the start |
| 0x1B8 | longest wait before it goes after a target |
| 0x1BC, 0x1C0 | cuboid it jumps to, cuboid of the hero that lets it out (-1: it does not hide) |
| 0x1C4 | how near to the border it goes for the Taunter |
| 0x1C8 | glow |
| 0x1CC | guard |
| 0x1E0 | the joint that is made bigger |

## Bridge panels

Floor panels of the two bridges between the doors and the arena (measured). They slide 11 units along their own y axis, away when the fight starts and back when she is dead. States (`BRIDGE_PANEL_*`): SETUP, RESTS, SLIDES. Vars: both places 0x00 and 0x10, progress 0x20 and its velocity 0x24, goal 0x28.

## Unknown

- Why she comes back for a hero with the Grindboots.

Camera 18, which her last state releases, is the camera of a boss fight; Drek on Veldin 2 has it too. One stands in her
arena at (211, 346, 142) (measured).
