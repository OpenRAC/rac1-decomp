# The last fight: the robot of Drek

The boss of the game, on Veldin (level 18). The robot is moby 1422, #875. Code: `drek_boss_fight.c`; what it shoots
with, the locks, the platforms and the cameras are in `rockets_and_platforms.c`, its Gadgebots in
`deplanetizer_and_gadgebots.c`, all in `src/overlays/l18_veldin2/`. The rest of the level is in
[veldin2.md](veldin2.md).

Where facts come from: **(code)** read from the C, and so is all without a tag; **(data)** read from the placed mobys of
PAL v2.00; **(assumed)** a guess that fits. Nothing was tested in a running game.

Times are in [ticks](README.md#words), lengths are in metres. The numbers of paths, cuboids and groups, and all places, are
(data).

| Class | Object | Update | Placed |
|---|---|---|---|
| 1422 | the robot | `drek_final_boss_robot_update` | 1 |
| 1423, 1249 | its seat, Drek in it | none | made by code |
| 1381 | quarter of an arena | `arena_piece_update` | 8 |
| 1584, 1892 | link to a quarter, what it looks like when broken | `arena_link_update`, none | 38, made by code |
| 583 | green lock | `thruster_pack_lock_green_update` | 4 |
| 586 | red lock | `thruster_pack_lock_red_update` | 2 |
| 587 | floating platform | `SinkingPlatformUpdate` | 28 |
| 582 | chooses the rail | `grind_rail_junction_update` | 1 |
| 644 | camera between the arenas | `boss_camera_transition_update` | 1 |
| 568 | mine | `update_mine_568_moby` | 20 |
| 624 | ring shot | `drek_boss_ring_projectile_update` | made by code |
| 628 | ring round the robot | `drek_boss_damage_ring_update` | made by code |
| 983 | electric ball | `drek_boss_electric_ball_update` | made by code |
| 1355 | missile | `drek_fight_missile_update` | 36 |
| 1906 | Gadgebot | `gadgebot_1906_update` | 18 |

## From start to end

1. **Giant Clank.** The robot waits (state 1) until Giant Clank is in cuboid 15. Scene 0 plays, then it circles at 15
   round (511, 631, 101) and fires rockets. When its health is 301 or less, the player is Ratchet again, the mission is
   done and scene 1 plays.
2. **To the first arena.** The robot flies ahead on path 57 at 12 m/s, and fires at the floating platforms that it
   passes within 24. The hero follows over them. The fight starts when the hero stands on the arena, round (438, 443,
   100).
3. **The arena breaks.** At 250 health the screen goes dark, the hero is put at the next platforms, and the camera shows
   how the robot throws an electric ball into the arena. Its quarters tip over.
4. **To the second arena**, round (585, 269, 100), over the next platforms. At 200 health the same happens there.
5. **Third arena**, round (610, 445, 104). When the hero lands, scene 2 plays, the platforms go away, and the camera
   shows the **red lock** in the middle of the arena. The hero has 1800 ticks to slam it. This arena does not break, and
   grind rails lead round it.
6. At 150, 100 and 50 health the robot flies to a **green lock** on the other side of the arena, opens it, and raises
   the red lock again, with 1800, 1200 and 900 ticks.
7. At 0 health it explodes and scene 3 plays. The hero has to slam a green lock. Then come scenes 4 and 5, the
   slide show, movie 11, and the menu of a won game.

When the time at the red lock is over, scene 7 plays (the Deplanetizer fires) and the hero starts again at the
checkpoint.

The robot finds out from the place of the hero how far the fight was (`BOSS_WAITS_FOR_HERO`), for the level may have
started again. Inside path 64 it goes on after Giant Clank, with 300 health; within 50 of an arena it goes on there,
with 300, 250 or 200.

## Phases

The robot has 350 health (data). `BossVars.phase` (`enum BossPhase`) goes up when the health is down to `(5 - phase) / 7 * 350`
(`update_drek_boss_damage_and_phase`).

| Phase | Where | Ends at | Attacks | Time for the red lock when it ends |
|---|---|---|---|---|
| 0 | first arena | 250 | rings, rockets | |
| 1 | second arena | 200 | and mines | |
| 2 | third arena | 150 | and Gadgebots | 1800 ticks |
| 3 | third arena | 100 | and chase | 1200 |
| 4 | third arena | 50 | all, balls too | 900 |
| 5 | third arena | 0 | all but mines | |
| 7 | | | beaten | |
| 8, 9 | | | scenes 4 and 5 | |
| 10, 11 | | | slide show, movie | |

BUG: these times are scaled for the frame rate twice, so at 50 Hz they are shorter: 3600 ticks are 2500 frames, which
is 50 seconds and not 60. (The 1800 ticks when the hero lands are scaled once, which is right.)

Hits (code): the Tesla Claw does three times its damage and a Blaster shot two thirds. Its own rings and rockets do
nothing, and mines only when the Suck Cannon fired them. The robot is as easy to reach as if its radius were half the
distance to the hero (`set_weapon_radius_from_hero_distance`).

## States

`Moby.state`, `enum BossState`. Each name starts with `BOSS_`.

| State | Name | What it does |
|---|---|---|
| 0 | `STARTS` | sets itself up, makes the seat and Drek |
| 1 | `WAITS_FOR_HERO` | see above |
| 2 | `FIGHTS_GIANT_CLANK` | |
| 3 | `LEAVES_ARENA` | the screen goes dark; the camera flies for 180 ticks |
| 4 | `WAITS_FOR_LANDING` | of the hero in the third arena |
| 5 | `STARTS_TIME` | the camera shows the red lock for up to 420 ticks |
| 7 | `IS_IN_SCENE` | |
| 8 | `WAITS_FOR_CAMERA` | |
| 9 | `BREAKS_ARENA` | makes an electric ball, throws it at half the way of the camera; the quarters tip at 0.73 of it |
| 10 | `FLIES_AWAY` | to the next arena, over the platforms |
| 11 | `WAITS_IN_ARENA` | until the hero is within 50 and stands on the arena |
| 12 | `CHOOSES` | the next attack |
| 13 | `SHOOTS_RINGS` | |
| 14 | `THROWS_BALLS` | |
| 15 | `FIRES_ROCKETS` | |
| 16 | `LAYS_MINES` | |
| 17 | `SENDS_GADGEBOTS` | |
| 18 | `GOES_TO_THROW` | to the place far outside from where it throws the balls |
| 19 | `CHASES_HERO` | |
| 20 | `SENDS_MISSILES` | once, when phase 5 starts |
| 21 | `OPENS_GREEN_LOCK` | and raises the red one; the next phase starts |
| 25 | `HERO_HAS_LOST` | |
| 26, 27 | `DIES`, `IS_GONE` | the end, by phase |

State 6 is not used. In states 2, 12, 13, 15, 16, 17 and 26 the robot keeps away: it circles the middle of the arena at
26 (15 with Giant Clank), towards the side across from the hero. It does 4 m/s when the hero is 16 away and 12 when they
are 8 away; with rings 2 to 5.5 (8 to 4 away), with rockets 6 to 10 (24 to 12 away). It does 20 while the hero grinds,
and 10 when it is outside the circle.

## Attacks

`choose_drek_boss_attack` takes a random one that the phase has: not the last one that came to its end, and no
Gadgebots right after the balls.

| Attack | What it does |
|---|---|
| Rings | one every 90 ticks: a ball falls, then a ring goes out over the ground, for 3 damage; jump over it |
| Rockets | two in each round of the animation for 600 ticks, in a curve to a marked place: one of five at the target, the others 1 to 10 from it |
| Mines | one every 15 ticks for 360 ticks, in a high curve to a random place of the arena; they slide to a target within 6 |
| Gadgebots | up to 11 out at once, let out on the ground 4.3 beside the robot; they walk to the hero and hit from 1.5 |
| Balls | one every 120 ticks, from about 60 away (data); the ball hurts on its way |
| Chase | flies after the hero for 600 ticks with a ring of 5.8 round it that hurts; it ends early when the hero is hurt or leaves the arena |
| Missiles | all 36 at once: they wander above, dive at random, stick in the ground, explode and come back |

- BUG: for the chase the code tests the distance of the hero to the arena of Giant Clank, 210 away. So the robot never
  chooses it (unless no other is found in 100 tries). It chases only after the hero has slammed the red lock.
- In the chase it is as fast as the hero at 12 m, faster when further away; from 4.75 to 20 m/s. It does not leave the
  arena further than 30, or 24 while the hero grinds. While the hero grinds the
  chase goes on for what is left in `extra_timer`; the chase after a slam does not set that.

### Gadgebots (1906)

They are placed hidden, in group 21, and used again and again (`enum GadgebotState`).

| State | Name | |
|---|---|---|
| 1 | `GADGEBOT_FLIES` | let out; long and thin at first, with a glow. The code can throw it to another place, but the robot gives the same place twice |
| 2 | `GADGEBOT_STANDS` | nothing to attack, and the hero within 10 |
| 3 | `GADGEBOT_WALKS` | up to 5 m/s, 15 to 45 degrees beside the straight way |
| 4 | `GADGEBOT_HITS` | from 1.5 |
| 5, 6 | `GADGEBOT_IS_THROWN_BACK`, `GADGEBOT_EXPLODES` | at the first hit: one or the other |
| 7 | `GADGEBOT_IN_SUCK_CANNON` | |
| 8 | `GADGEBOT_IS_HIDDEN` | can be thrown |

They attack only what is inside path 60, round the third arena. For a hero outside they go near. All are hidden when a
scene starts.

## The locks

Both are for the Power Slam of the Thruster Pack.

**Green lock (583).** Four round the third arena (data). The robot opens the one on the other side of the arena. First
its two doors open, then a button comes up. It closes by itself a few frames after the robot is there. A slam closes it
too; BUG: the code does not look where the hero is, so a slam anywhere closes all open ones. While phases 2 to 5 last,
nothing else was found that a slam on a green lock does; at the end (phase 7) it starts the last scenes.

**Red lock (586).** #209 stands in the middle of the third arena (data). When it is up it shows its time and an alarm
sounds. A slam ends that, and the robot starts its chase. `poll_red_lock` tells the robot what came of it.
#210 is another one, on the way to the fight ([veldin2.md](veldin2.md)).

## Arena pieces (1381)

Four quarters in each of the first two arenas (`enum PieceState`).

1. The robot breaks the arena: the quarters tip to their places in cuboids 0 to 7, and stones come down. The links
   (1584) on them go along, and get a second moby (1892) on top: the look of the broken quarter (assumed).
2. #865 and #868 fall when they have tipped half way (data).
3. The others fall when the hero has stood on them for half a second and then is on the ground somewhere else: 5 ticks
   after that. In US and PAL v1.00 a moment on it is enough, but it takes 30 ticks.

## Platforms (587)

28 in groups 10, 11 and 12 (data). Most float until the robot comes within 24. 60 ticks later they are loose: they
tilt and spark, and sink faster and faster when the hero steps on them, some already when the hero is near. The robot
fires a rocket at the nearest one in front of it, but that is only to look at. Others wait for the robot and sink at
once when it flies away. A hero who goes down with a platform dies. These falls are counted: from the third to the
twelfth the platforms tilt and sink slower, down to two thirds.

## Paths and places

| Path | Use |
|---|---|
| 57, 58, 59 | from Giant Clank to the first arena, to the second, to the third |
| 60 | round the third arena |
| 64 | round the start, after the fight of Giant Clank |
