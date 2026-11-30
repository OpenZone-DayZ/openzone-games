# The fan held up in every pose: the fan's own clips (2026-11-30)

The owner (in Russian; here in English): "let's look at the poses and animations now. First --
why can't the hand be raised in the standing pose?", then "with an animation of our own, could
the cards be held in the hands in the sitting poses too?", "i want the squatting animation",
"basically yeah do all the animations we have listed now as our own", and, on the tools, "if you
manage to sort out the animations and a codec of our own, add it to the MCP" and "look for such
implementations in other MCPs and open tools for DayZ".

## 1. What was in the way

- **No pose was ever taken.** `OZG_PoseDriver` stepped through a pose with a static method
  named `Step`, called bare as `Step()` from `Apply`. The game declares a `class Step`; the bare
  call compiled as that class's constructor and did nothing (the dayz-modding skill warns of it).
  Renamed `TakeStep` and called qualified: every pose is now taken at the first try or two
  (`pose crosslegged taken`, `legsout`, `campfire`, `squatting` in the client log).
- **Two sitting gestures refuse anything held.** The game's `EmoteSitB` (legs out) and
  `EmoteCampfireSit` refuse while the hands hold something (`EmoteCondition`), and the campfire
  one hides it. `OZG_Emotes.c` lets both play with the fan (and only the fan) and keeps it shown.
- **The fan was held as the game holds a paper at rest**: the one-handed set's clips, the hand
  at the hip. The game raises a held thing only in action loops (the compass, a note read),
  which a sitting gesture does not allow.

## 2. The fan's own animation set

`OpenZone_Games/anims/ozg_hand.asi` names the game's one-handed set as its parent and overrides
the lines the poses play: `Locomotion.Erc.Idle` and its five variants (standing),
`Gesture.SitACro.*`, `Gesture.SitBCro.*`, `Gesture.CampfireCro.*` (In, Loop, Out) and
`Locomotion.Cro.Idle` (the squat). `OZG_Hand.c` registers it for `OZG_Hand` with the paper's
grip. Seen on the stand first with the game's clips in place of ours: the standing idle replaced
on the local player and on a bot, the sit-A gesture playing the set's clips -- no graph file is
shipped, so no conflict with a graph-replacing animation mod (the stand runs one).

The squatting pose is now the crouch stance alone (settings version 10 takes SFP's squat gesture
out of a file that still has it: it hid the fan); with the fan in the hands the crouch plays the
squat.

## 3. Clips of our own, and the codec they needed

`.anm` is a binary format the game's tools write. Two open readers/writers exist
(`arma-tools/arma-file-formats-rs`, Rust, no licence; `d-addison/hollow-country`, Python, all
rights reserved): both were read for facts only. The codec written here reads and writes back
byte for byte every player clip of the game (7,415) and decodes them to floats; it now lives in
the `dayz` MCP (`assets/anm.py`, `assets/skeleton.py`, the tools `anim_inspect` and
`anim_render`), with the format in the dayz-modding skill (references/anm-format.md).

`tools/make_fan_clips.py` makes the eleven clips from the game's, every frame:

- the body is the game's clip for the pose (the campfire on its empty-handed clips: the
  one-handed ones key the item's bone and carried the fan off into the air);
- the right arm starts from the compass loop's, then two-bone IK takes the wrist where the fan's
  middle is 26 cm before the eyes and 28 cm below them, the elbow pointing down and out (with the
  compass's elbow kept, the elbow went up past the face by the fire);
- the hand is turned so the fan's faces look square at the eyes, its top as up as can be: the fan
  leans back about 47 degrees, faces to the holder, backs to everyone else;
- sitting down the arm comes up over the second half of the clip, getting up it goes down over
  the first half;
- the squat is built from the standing idle (the game's crouch stands one foot back on its toes):
  the pelvis down to 0.38 m and leaned 25 degrees, both feet flat under the knees by leg IK, the
  left forearm on the left knee.

Where the game puts the fan was measured on the client (stand tools below): the item's bone is at
`hand * inverse(grip RightHandOrigin) * grip RightHand_Dummy` (within 1 degree and 6 mm of the
offline FK), and the fan's faces look along that bone's +Y. A first build aimed the other way and
the holder saw the backs.

## 4. Seen on the stand (DayZDiag 1.30.164423, UA client)

- Standing: a bot at a floor game holds the fan before his chest, elbow down, backs outward.
- Cross-legged, legs out, by the fire: in the first person the fan is in the right hand before
  the chest with its faces to the player; the left hand on the knee (cross-legged, by the fire)
  or on the ground behind (legs out).
- Squatting: a deep squat, seen from behind and in the first person, the fan in the hand.
- The clips load: no line about them in the client's RPT; the poses are taken (log above).

Not seen: the sit-down and get-up clips frame by frame in game (they were drawn offline); a
second player watching the sitting poses (bots do not sit); the English client (no text
changed).

## 5. Stand tools

- `oz_games op=grip who=<me|id>`: the world frames of a few bones and of the item in the hands,
  as the server has them. The server's skeleton lacks `RightHand` and `RightForeArm`.
- `tgp op=ask do=grip text=<self|near>:<bone|item>` then `tgp op=told`: the same, as the client
  draws it (`near` is the nearest other character); `RightHand_Dummy` and `item` are what the
  grip work needs.

## 6. Left open

- The grips of the other held things (cards, the deck, the board, dice, the kit): the owner's
  next word, "fix how the items sit in the hands ... if wrong, pick a better grip or make one".
- Card pictures on the fan's faces, now blank: the owner's word.
- The Workshop: not published.
