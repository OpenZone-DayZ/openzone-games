# What laying out a game costs a client (2026-12-02)

Players complain that the picture stutters while they move the hologram of a board, a deck
or a can of dice, and that the frame rate is lower even while it stands still. The owner
asked whether the rays are to blame. Measured the same evening on two terrains; nothing in
the mod was changed.

## How

- Retail server and retail client 1.30.164423, window 1920x1080, no vsync, the window in
  front; i9-12900KF, RTX 4090. The mods from the Workshop: CF, the core, OpenZone Games
  0.8 (3845773524), the terrain, and a probe of its own.
- The probe `OZGFpsProbe` (not in this repository; source, profiles and every frame's row in
  `E:\dayzmod\testserver\games-fps\probe`) puts `TickCount` around every part of the game's
  hologram, the mod's additions and `OZG_Ring.Compute`, and turns the camera by itself
  (`HumanInputController.OverrideAimChangeX/Y`), so that every run aims the same way. A phase
  is 8 s of frames. Variants: as shipped; the ring switched off; the game's own judgement
  alone (no code of the mod in `EvaluateCollision`).
- Stand root `testserver\games-fps`, worlds 85 (`ozfps.NHChernobyl`) and 86 (`ozfps.dz_map`,
  "STALKER: DayZone | Map Public", Workshop 2469798930).

## The two symptoms are two causes

| Place | no hologram | hologram, still | hologram, moving | jerks while moving | one ring |
|---|---|---|---|---|---|
| NH, open field | 296 fps | 281 | 277 | none | 0.75 ms |
| NH, Yanov station, floor | 261 | 191 | 177 | 4.1 a second, 23 ms | 17.5 ms |
| NH, Yanov station, window bench | 232 | 173 | 136 | 3.7 a second, 53 ms | 46 ms |
| DayZone, meadow | 283 | 268 | 266 | none | 0.24 ms |
| DayZone, depot on the Garbage, concrete plates | 217 | 132 | 90 | 4.1 a second, 82 ms (worst 92) | 79 ms |

The board, the deck and the can of dice gave the same numbers on the bench (136 fps, 53 ms
jerks, ring 46 ms each): they share the hologram and the ring. The 64 things in a board's
slots cost nothing.

**The jerks are `OZG_Ring.Compute`.** The gaps between them are 252 to 253 ms, the client's
"at most four times a second", and all but two or three of some thirty fell on a frame that
ran the ring (the rest are the frame after). With the ring switched off there are none at the
same places (worst frame 9 to 11 ms). Standing still does not stop it: the camera's own
sway moves the spot by more than the 1 cm the ring takes for "the same spot", 0.25 to 0.5
rings a second at rest, each a jerk.

**The lower rate at rest is the game's own hologram**, judged every frame
(`IsBoxCollidingGeometry`, `IsBoxCollidingGeometryProxy`): 0.07 ms in the open, 1.1 ms in
Yanov, 2.4 ms at the depot. The game's judgement alone gave 196 fps against our 191 on
Yanov's floor and 135 against 132 at the depot; a vanilla `WoodenCrate` on Yanov's floor went
from 279 to 199. The mod adds about 0.1 ms at rest where the spot is good. Where it is
refused, `OZG_GameWhy` runs the game's checks a second time: up to 1.1 ms more in Yanov and
2.3 ms at the depot, every frame.

## Not the rays

One ring taken apart (average of a ring, milliseconds):

| | road surface | floor rays | body boxes | sight rays | whole |
|---|---|---|---|---|---|
| Yanov, floor | 203 calls, 15.4 | 0 | 15, 1.6 | 15, 0.2 | 17.5 |
| Yanov, bench | 322, 24.7 | 146, 1.1 | 136, 13.4 | 13, 0.2 | 46.9 |
| DayZone, plates | 316, 0.8 | 98, 1.3 | 122, 75.6 | 12, 0.3 | 78.0 |
| open field | 203, 0.55 | 4, 0.0 | 15, 0.1 | 15, 0.0 | 0.7 |

The rays are 2 to 3 percent of a ring. What is dear is `SurfaceRoadY3D` inside a building
with a heavy road surface, and `IsBoxColliding` beside a thing with a heavy geometry. One
call of each, microseconds:

| | DayZone, plates | Yanov, bench | Yanov, floor |
|---|---|---|---|
| `SurfaceRoadY3D` | 2.6-3.6 | 77 | 80 |
| `RaycastRV`, Geom / Fire / View | 12-16 / 14 / 8 | 7.8 / 10.6 / 7.2 | 7.4 / 9.9 / 7.1 |
| `RayCastBullet` | 3.9 | 41 | 33 |
| `IsBoxColliding`, a body | 627 | 89 | 88 |
| `IsBoxCollidingGeometry`, the mat's box (the game, every frame) | 1335 | 652 | 683 |
| `BoxOverlapBullet` | 18 | 147 | 20 |

Only the game's rays (`RaycastRV`) stay cheap everywhere.

## Where it is dear

A ring at every 0.8 to 1 m of a square around a point (mean, 95th percentile, worst, ms):

| NHChernobyl | | DayZone | |
|---|---|---|---|
| Rostok, the yard | 0.36 / 0.63 / 0.68 | village house | 1.2 / 2.3 / 4.1 |
| a vanilla workshop | 1.3 / 2.7 / 4.1 | the village bunker | 0.9 / 1.9 / 3.7 |
| Cordon, a village house | 3.6 / 8.0 / 13 | Agroprom, the yard | 1.4 / 2.7 / 5.5 |
| Skadovsk, the hold | 8.9 / 19 / 27 | the depot | 14 / 36 / 90 |
| Yanov station | 20.6 / 41 / 56 | | |

Many simple things are not what hurts: 335 and then 566 crates and tables within 25 m of an
open spot took a ring from 0.24 to 0.86 and 1.9 ms.

## What follows (not built)

- Seats worked out only after the hologram has stood still for about 0.3 s, a slice of the
  ring a frame (about 1 ms), not a whole ring in one frame; the floor read by `RaycastRV`
  with the road surface as the second word; the body's box asked last, and rarely.
- The game's checks for our own projection several times a second, not every frame, and the
  reason of a refusal not worked out a second time.

The bounds are above: without the ring no jerks at all, and without the per-frame judgement
the rate at rest is the rate without a hologram.
