# Gaspar's objects

Level 9, the Blarg depot on Gaspar. The code that only this level has:

- `src/overlays/l09_gaspar/asteroids_airship_debris.c`: nearly everything, from the airships to the shuttle.
- `src/overlays/l09_gaspar/shuttle_and_breakables.c`: the flight of the shuttle, and the lamps.
- `src/overlays/l09_gaspar/sky_shells.c`: the sky and the liquid that covers the ground.

Tags: (seen in game code) is what the matched C does. (measured) was read from the level's own data in the PAL 2.00
files: placed objects, their vars, missions and texts. (assumed) has no proof. (tested) was seen in the
[running game](testing_in_game.md).

State 0 of an object sets it up once. Times are in [ticks](README.md#words). `command` is the field by which one object
starts another.

| Class | Object | Update | Placed |
|---|---|---|---|
| 11 | vendor | `vendor_update` | 1 |
| 52 | seeker | `seeker_update` | 40 |
| 193 | chomper | `chomper_update_l09` | 81 |
| 258 | spatial trigger | `moby_spatial_trigger_update` | 8 |
| 263 to 267 | asteroids; 265 is the belt | `AsteroidBeltUpdate` | 1 of 265 |
| 276, 1298, 1299 | display, and damaged | `display_update` | 5 of 276 |
| 605 | bolts in the ground | `buried_bolts_update` | 20 |
| 664 | floating platform | `platform_664_update` | 6 |
| 803 | Swingshot target | `swingshot_versatarget_update` | 12 |
| 805 | spawn point | `checkpoint_update` | 6 |
| 1000 | Helpdesk hint | `help_hints_update_l09` | 1 |
| 1023 | paratrooper | `blarg_paratrooper_update` | 34 |
| 1134 | gold bolt | `gold_bolt_update` | 2 |
| 1150, 1151 | lift | `PathPlatformL09_Update` | 2, 3 |
| 1172 | refueling station | `refueling_station_update` | 10 |
| 1181 | link of a chain | `airship_chain_link_update` | 124 |
| 1182 to 1189 | parts of an airship | `airship_part_update` | 10 of each |
| 1201 | turret | `turret_update` | 3 |
| 1206 | area that hurts | `damage_causer_update` | 9 |
| 1212, 1213 | ships in the distance | `background_ship_1_update`, `background_ship_2_update` | 3, 4 |
| 1285 to 1288 | barrier, whole to broken | `barrier_update` | 3 of 1285 |
| 1290 | Pilot's Helmet | `pilots_helmet_update` | 1 |
| 1320 | wreck that floats | `floating_ship_piece_update` | 6 |
| 1766 | shuttle | `shuttle_1766_update` | 1 |
| 1849 | lamp | `BreakableL09_Update` | 83 |
| 1885 | spawner | `spawner_1885_update` | 5 |

Crates: 111 with bolts, 8 with Nanotech, 33 of metal, 12 that explode, 31 with ammo. Classes 279, 284, 313, 320, 321,
324 and 417 are debris that the code makes; the level places none.

## The order of the level

There is one mission, to find the Pilot's Helmet, known from the start and done when the hero has it (item 7,
measured). No object waits for an enemy or an airship; the way is made of lifts, platforms, Swingshot targets and the
shuttle. The one gate in it is a lift that works only after the hero was in cuboid 12 (measured). The airships are an
extra: shooting them down gives wrecks to stand on and a skill point.

The liquid has its surface at height 25. What falls in it splashes and sinks. The debris treats the ground there as
burning, and it is lava: the hero is thrown up, loses health each time and burns to death (tested).

## Airships

Ten airships hang above the level, each on a chain that ends in a refueling station.

- An airship is eight objects, classes 1182 to 1189. Class 1184 leads: the others find it within 20, keep their place on
  it and copy its `command`. It bobs and sways.
- Shoot the refueling station until its health is gone. It explodes and gives `command` 1 to the first link of the
  chain.
- Each link drops, waits 10 frames, gives the command to its neighbours and explodes. So the chain burns up link by
  link.
- When the command reaches the airship, every part waits 10 to 50 frames, explodes, falls with smoke, splashes and
  sinks.
- Row 57 + the number of the airship in `gSpecialItems` says that it is down, and row 56 that any is. On a later visit
  it is gone, with its station.

When all ten are down, `help_hints_update_l09` gives skill point 14, "Destroyed" (the row of the text table).
Every part counts itself each frame, and the skill point comes when the count is 0.

Vars of the station: health, first link 0x70, frames to the explosion 0x74, number of the airship 0x76, another object
that gets the command 0x78. An airship part has the number at 0x68.

**Wrecks (1320).** Six platforms lie 5 below the surface. Each has the leader of an airship in its vars, and rises when
that one is gone. They belong to five of the ten airships; one has two wrecks (measured).

## Platforms, lifts and shuttle

**Platform (664).** It bobs, sinks and tilts under the hero, and carries them. Half a second after they left it rises.
The wrecks do the same once they are up.

**Lift (1150, 1151).** It goes between the ends of a path. It starts when the hero steps on, or when they are nearer to
the other end. On the way down it stops for half a second if they stand below.

**Shuttle (1766).** A small platform over the liquid, on path 62, at speed 10 (measured). Stepping on starts it. After
the first ride it also comes to the hero when they enter the cuboid at the other end. It slows down near the end, flies
higher when it is faster, and leaves ripples below. After its mission is done it starts at the far end.

## Turret (1201)

The hero gets on by standing within 1.2 of the seat, and off with Triangle. The left stick turns it all the way round
and tilts it by up to 30 degrees. Circle fires the two barrels in turn; a shot flies at 60 per second for 90 frames.
Five ships of class 1212 shot down while the hero rides something, such as the turret, give skill point 15.

## Asteroids (263 to 267)

One object, the belt, makes all the others. At the start there are 23 on their way down and 50 on the belt's path. Then
it keeps the path full and drops one more about every 40 frames.

- A falling one comes from far outside at speed 110 to 130, to a random point within 250 of the middle. On ground it
  bursts into fire and ten fragments, with a shake of the camera when that is within 15. In the liquid it makes a
  splash.
- Those of the belt follow the camera, so nobody can reach them.
- What is further than 100 away is drawn at 100 and smaller, so that it is never cut off by the far plane (the reason is
  assumed).

## Things that break

- **Display (276)**: three hits, each puts the next class in its place (1298, 1299, 1300). What is kept
  for later visits is by mistake not the number of the display (save id 0), so it is whole again then.
- **Barrier (1285)**: four hits, classes 1285 to 1288, then it is gone. Rows 67 to 69 of `gSpecialItems` are set, but
  they are cleared at the start of the level. The map reads them, and shows the part behind a broken barrier.
- **Lamp (1849)**: any hit; four to seven bolts, eight pieces (1851) and the broken lamp (1850).

## Areas that hurt (1206)

Nine rows of spheres, 12 to 14 long and 1.6 to 3 wide, in the tunnel at the bottom of the level. Each takes one health
(measured).

## Helpdesk hint (1000)

In cuboid 40: the Devastator is good against the paratroopers. The hero who has a Devastator does not hear it; it is
marked as played.

## Oddities

- An asteroid adds its second turn to `rot.x` and stores the sum in `rot.y`, so the two angles stay close together.
- The splash of an airship part takes the sideways speed of its particles from two vectors that nothing cleared
  (the smoke clears one of them, in one frame of three).
- The hum of the stations and of the areas that hurt does not come back once its voice was lost: the test for that asks
  for the lost voice and for no voice at the same time.
