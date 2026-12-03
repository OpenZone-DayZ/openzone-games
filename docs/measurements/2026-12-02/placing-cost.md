# What laying out a game costs a client (2026-12-02)

Players complain that the picture stutters while they move the hologram of a board, a deck
or a can of dice, and that the frame rate is lower even while it stands still. The owner
asked whether the rays are to blame. Measured the same evening on two terrains; the fix
that followed, and what it gave, is the last section.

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
"at most four times a second", and all but at most two of some thirty fell on a frame that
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

## What was built (2026-12-03)

The owner said to fix it. `OZG_Ring.c`, `OZG_Hologram.c`, `OZG_Aim.c`, `OZG_AimHud.c`:

- **The ring is worked in steps.** `OZG_Ring` is an object: a step is one direction of the
  floor read or one radius of a candidate. The server still works a ring out at once
  (`Compute`). A client counts the seats only once the hologram has stood within 3 cm for
  0.3 s, then two milliseconds of a frame at a time, and keeps them while it stays there;
  until then the panel says "Seats: ..." ("Місць: ..."). The sight ray is asked before the
  body's box: it is the cheap one, and alone it turned down 39 to 74 percent of what the box
  would have.
- **The game's checks of our hologram** are asked eight times a second while it moves and
  twice a second while it stands, not every frame. A dear one notes its refusal as it
  answers, so the reason is not worked out a second time.

Not built from the list of the day before: the floor read by `RaycastRV` first. It would
move seats, and a slice keeps the road surface to 2 ms of a frame anyway.

**The same seats.** The new ring against a copy of the published one, seat by seat to 1 mm,
at every spot of the area scans above: Yanov station 408 spots, Skadovsk 423, the Cordon
house 408, Rostok's wall 572, the depot 426. Of 2237, none differ. A ring's mean cost, old
to new: Yanov 19.2 to 17.5 ms, Skadovsk 9.4 to 6.9, the house 3.7 to 3.6, the wall 1.7 to
1.7, the depot 28.6 to 10.4.

**After**, the same probe, spots and aim (fps without a hologram / hologram still / moving):

| Place | before | after | worst frame after | seats shown after a stop |
|---|---|---|---|---|
| NH, Yanov station, floor | 261 / 191 / 177; 23 ms frames 4.1 a second | 307 / 288 / 278 | 8.1 ms | 0.4 to 0.5 s |
| NH, Yanov station, window bench | 232 / 173 / 136; 53 ms frames 3.7 a second | 229 / 217 / 218 | 7.8 ms | 0.46 s |
| DayZone, depot | 217 / 132 / 90; 82 to 92 ms frames 4.1 a second | 235 / 224 / 218 | 9.0 ms | 0.6 s |

- The bench is the first variant of the fix (the game's checks eight times a second at rest
  too, slices of 1 ms); its run with the final one was spoiled by a hand on the mouse.
- On the floor the hologram was moved by hand ten times during the still phase (the owner at
  the client): the seats came 0.4 to 0.5 s after every stop, and no frame passed 8.1 ms.
- The rate without a hologram moved between evenings (the floor: 261 before, 272 and 307
  after); compare within a row. At rest the hologram now costs 4 to 6 percent of the rate,
  the game's own checks twice a second.
- At the depot the count is 43 slices, 92.6 ms of work, the frames of it 9.0 ms at most.

**A lay-out before the count.** The server counts its own ring when the deploy completes,
as before. A spot with room for fewer than two, laid out in the half second before the
client has counted, is refused by the server with "No room for two players" and the deck
stays in the hands (seen twice at the depot).
