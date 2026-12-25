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
  as the server has them. (Corrected 2026-12-26: this line used to say that the server's skeleton
  lacks `RightHand` and `RightForeArm`. It has them; their numbers are below zero, and the tool took
  any such number for "no bone". It asks for -1 now, and so does the client's one below.)
- `tgp op=ask do=grip text=<self|near>:<bone|item>` then `tgp op=told`: the same, as the client
  draws it (`near` is the nearest other character); `RightHand_Dummy` and `item` are what the
  grip work needs.

## 6. Grips (later the same evening)

The owner: "fix how the items sit in the hands -- the fan, cards, boards, dice, the card sharp's
kit; if wrong, pick a better grip or make one", then, on the fan, with pictures and photographs:
"the fan should be in the palm", "the three lower fingers in a fist, the index and the thumb hold
the cards", "just make your own instead of searching the game", "the wrist is bent at a strange
angle, it should not be" (a booklet held up to be read), "tilt the fan so the finger does not go
through it, and move the index finger away a little".

A grip clip keys the hand, its fingers, `RightHandOrigin` and `RightHand_Dummy`; the game holds
the hand at `hand(body) * inverse(RightHandOrigin)` and the item at that hand times the dummy's
key. `tools/make_grips.py` makes grips of our own from game grips: their fingers (or fingers of
its own), the dummy's key moved to where our model should sit (`OpenZone_Games/anims/grips/`).
Each was seen on a bot (`hold`), first as stand-only classes side by side, then from the mod:

| Thing | Grip | Before |
|---|---|---|
| folded board | own: hung beside the thigh by its long top edge, the fingers (Chainmail's) on its outer face | the game's default (an apple's): held by a corner before the thigh |
| can of dice | the game's food can (seen beside a can of beans: the same) | the default |
| die | own: pinched between the thumb and the index finger by its middle | beside the fist |
| chess piece, disc | own: in the same pinch by its base, pointing along the fingers | beside the fist |
| deck, one card, the kit | the game's matchbox, punched card, tuna (as they were: right) | -- |
| fan | own hand: the middle, ring and little fingers in a fist, the fan pinched between the thumb's pad and the side of the index finger, standing across the palm with its faces to the thumb; the index turned 12 degrees towards the middle finger and the fan's plane kept clear of the whole finger | the paper's: held by its edge, its pivot where the sheet's middle would be |

With the cards across the palm, the faces look at the eyes while the palm looks to the side,
and the wrist can stay straight: `make_fan_clips.py` now puts the elbow where the hand's own axis
points back to and tries the fan's lean (-60 to 60 degrees round the line of sight) for the
straightest wrist, then gives half the hand's turn to the forearm's roll bone. The wrist bend, by
the generator's own measure: standing 18, cross-legged 15, legs out 8, by the fire 30, squatting
30 degrees (it was 51-79 with the fan lying on the index finger's pad, and 67-90 before). A sitting
gesture's clip keys the fingers of its own (an open hand): every fan clip now keys the right
hand's fingers to the grip's.

## 7. Card pictures on the fan

Each card of the fan is two selections now: `cardN`, the back (the deck sheet's back, as before),
and `faceN`, the face, a single card's whole picture with the single card's material
(`models/src/hand.py`, model.cfg sections). The script puts on eight cards of the deck's own look,
drawn by the fan's network number (the same on every client) and sorted by suit and rank: not
the holder's cards -- whoever stands behind him learns nothing. A face emptied with
`SetObjectTexture(i, "")` drew the model's own picture (the backs so emptied did hide); the fan
now shows and hides its cards through `simpleHiddenSelections` (card1..8, face1..8).

## 8. The squat, after SFP's

The owner: "your squatting animation is wrong, look at how SFP does it". SFP's squat is the gesture
65008, "GopStyle" (`SFP2_anim_scripts/anm/legacy_sfp2/GopStyle/gopStyle_loop.anm`); its pose was
measured and drawn beside ours, nothing of it copied: the pelvis 0.35 m up and 0.12 m behind the
heels, the back leaning forward 17 degrees, the knees bent to about 30 degrees, wide (0.30 m out)
and forward, the feet wide under the body, the forearms on the knees. Ours was the pelvis over
feet set forward. `squat()` now squares the hips, spine and neck first (the standing idle it
starts from stands on one leg), then: the pelvis 0.35 up and 0.12 back, tilted 25 degrees, the
back leaning 15, the feet 0.185 out and under the body, toes out 25 degrees, the knees forward and
wide (both 35 degrees, hips 84), the left forearm across the left knee. The loop is a still pose.

## 9. The bots take the poses

`posetour who=bot1,bot2 secs=5` (stand only): the bots take cross-legged, legs out, by the fire
and squatting in turn, each held five seconds, getting up between. The game updates a character's
gesture manager only for a selected player (`PlayerBase.CommandHandler`, `IsPlayerSelected`), so
a gesture asked the usual way (a sync juncture) never starts on a bot; the server plays it at
once (`EmoteManager.PlayEmote`) and ends it with `EndCallbackCommand`. Seen on the stand: both
bots sat, sat with legs out, by the fire, squatted, with the fan in the hand.

## 10. VPP: the poses page without gesture numbers

The owner: "in VPP remove the poses' linking (they are ours now)". The Poses page of the "Ігри"
module (`OpenZone_Games_VPP`, release 0.3) has no gesture any more: not the list's column, not the
card's box, not the check whether this client has the gesture; the page's line says the poses'
animations are the mod's own. The mockup (`docs/specs/2026-11-12-openzone-vpp-mockup/project/
GamesPoses.dc.html` in the series' notes) was changed and the layouts converted again by
css2layout. The settings file still holds each pose's gesture (14, 15, 13, 0); the poses without
cards stay the game's own (the owner: not to be done).

## 11. Published

On the owner's word ("push everything to git and the Workshop"), just after midnight on
2026-12-01: OpenZone Games 0.5 (Workshop 3845773524, 24.35 MB) and OpenZone Games for VPP Admin
Tools 0.3 (3845883015), both read back as this upload; the pages' descriptions unchanged, the
change notes in English and Ukrainian.

## 12. Left open

- The squat's loop is a still pose (the standing idle's breathing went with the squaring).
- The VPP page was compiled on the client, not opened and looked at.
- Seen on bots and in the owner's own view; the English client, and the poses taken from the
  game's window by a player, were not looked at again after the grip changed.

## 13. The squat with the hands empty (2026-12-01)

The owner, on the poses at games with no cards: "for boards and dice our own squat without the
fan is enough, the other poses can stay the game's (the base game has no squatting)". The game's
crouch is changed nowhere else: a seated player with no fan who crouches (in no gesture) gets an
invisible item into his empty hands, `OZG_Rest` (the game's `\DZ\data\empty.p3d`, which the game
itself gives only to invisible buildings), and its animation set `anims/ozg_rest.asi` plays our
squat for the crouch:

- `ozg_rest_squat` (`tools/make_fan_clips.py`, mode `squat_empty`) is the fan's squat built from
  the empty-handed standing idle: both forearms across the knees, the hands as that idle holds
  them (drawn beside SFP's squat: the same lay of the arms);
- the set's parent is the game's one-handed set, which holds an item in the campfire gesture and
  the standing idles: those lines point back at the game's empty-handed clips; the two other
  sitting gestures are the game's empty-handed ones already;
- its grip `ozg_grip_rest` (`tools/make_grips.py`) is a game grip with the empty-handed idle's
  fingers, so the hand hangs open whichever of the two the game takes the fingers from;
- `OZG_Session.Fans` (once a second) puts it into the hands and takes it away: it comes in a squat
  with empty hands at the player's own seat, goes when he stands up or leaves the seat, and gives
  way to the fan when cards are dealt to him. A sitting gesture begun from the squat keeps it to
  its end; legs out and by the fire allow it as they allow the fan. Out of the hands it deletes
  itself, like the fan: whatever the player takes into his hands takes its place.

Seen on the stand (two bots at a board, `posetour`): from their first getting up they held it, and
sat cross-legged, legs out and by the fire with it (each gesture `can=true playing=true`); in the
squat both held it, and the server's skeleton had the head 0.345 m above Spine3, as our squat has
it (0.34; the game's crouch 0.23); standing again, the hands were empty. No line about the set, the
grip or the empty model in the server's log or the client's RPT.

## 14. The window's column after "Встати" (2026-12-01)

The owner: pressing "Встати" in mid-deal made the right column slide over the panel of sleights.
The two choices (discard, leave the seat with the cards) take more room than the panel leaves, so
the column moves up into the panel's place and the panel should give way -- but the click
repainted only the column. The clicks that change the column (stand up, fold, the pose, a seat the
host picks) now repaint the column, the log and the panel together (`OZG_GameMenu.RepaintColumn`).
The owner checked it on the stand.

## 15. Published (2026-12-01)

On the owner's word ("the pose is ok, push and publish"), half an hour past midnight: OpenZone
Games 0.5.1 (Workshop 3845773524, 24.39 MB), read back as this upload; the glue for VPP did not
change (0.3). The change note in English and Ukrainian names the squat and the column.

Not looked at: whether a quickbar item still comes into the hands while a player squats at a game.
The game swaps what the hands hold for it only if the held thing can go somewhere
(`PlayerBase.OnQuickBarSingleUse`: a swap, else a forced swap), and the squat's invisible item,
like the fan, goes into no cargo.

## 16. The quickbar on the squat, and a key to stand up (2026-12-01)

The owner: "fix it right away". The first fix let the fan and the squat's invisible item into a
pocket (the game's swap needs somewhere to put what the hands hold), where they delete themselves
a moment later. The owner: "what if I put it into a chest?" -- and checked it on the stand with an
OpenZone Storage box (the stand loaded Storage for this, with a bridge of its own on another port
and a throwaway database, then went back as it was). The box took the invisible item out of his
hands into its record twice; the item deleted itself inside the box; at the next turn Storage
found the box and its record disagreeing ("the box holds 0 root(s), the record says 2"), logged
an error and set the record to the box. Rolled back: both things refuse every pocket again, as
published -- and so Storage refuses them too, for it asks the item's own `CanPutInCargo` before
any move into a box (`OZS_Ops.Welcome`).

Instead, the owner: "let's just make a quick key to stand up, on the panel you see when the
window is closed". `UAOZGStand` (data/inputs.xml, default U: bound in the game's presets only for
the terrain editor; K and T are the radio's), in the series' OpenZone tab as "Games: stand up from
the game". Seated near his game a player reads "[J] — open the game window · [U] — stand up from
the game" (`OZG_AimHud`). The key asks the server what the window's "Stand up" asks
(`OZG_MissionGameplay.OZG_StandUp`, `OP_STAND` without a choice): outside a deal he stands up at
once; at a deal the server wants to know what becomes of the cards (`SAY_HOW`; a game for stakes
discards them by itself) and the window opens on that question (`OZG_GameMenu.AskStandNext`); a
board's or dice game's window has no such question and opens as it is. Standing up takes the
invisible item away, and the quickbar is the game's again.

Seen on the stand on the way: folding a game put the gathered deck into the folder's hands
from the server, and the diag client then took nothing into its hands until it reconnected
(put down then to the game's diag-only inventory code, as after folding a board on 2026-11-26;
it was the mod's own, section 21).

## 17. Standing up in mid-game, game by game (2026-12-01)

The owner: "have we tested standing up in every kind of game -- preferans, ochko, bridge,
draughts, chess, poker?" Live only durak had been (2026-11-24: standing up between games, leaving
the seat with the cards and the same player taking it over, the host removing a seat). What
standing up does is the game's `DropSeat` (the cards discarded) and, for a seat left with its
cards or a player away, `SkipAbsent` (the moves he may skip are skipped for him; a move he must
make waits for whoever sits down, or for the host to clear the seat or fold); a game for stakes
always discards (the session).

| Game | Standing up discarding |
|---|---|
| durak | his hand and the table to the discards, everyone draws, the next seat attacks; one seat left: no durak |
| ochko | a player: his bet goes to the bank, the rest is his; the banker: the round is void, bets back, the bank passes on |
| hold'em | he folds, what he put in stays in the pot; one left takes it |
| preferans | the deal is thrown in unscored; the sheet stays |
| bridge | the deal is thrown in unscored, the same dealer deals again |
| chess, draughts, giveaway, corners, nardy | he loses the game ("left") |
| dice games | he is out; the last one left wins |

The stand's two players by chance learnt to stand players up: `gfuzz` (the games for stakes
and the later ones) got `drop=` and `away=` per mille of moves, as `fuzz` had, and both now take
it for a defect when a game waits for a seat whose player stood up (at a table that seat is free,
and the game would wait for ever), `fuzz` no longer playing for such a seat. Every game, 0
defects: ochko 150 deals with 53 standing up, hold'em 150 deals of six with 59, preferans 150
deals with 105, bridge 150 deals with 136, dice poker 100 deals with 126, high roll 100 deals with
20 (`gfuzz`, chips kept to the chip); durak 40 games with 101, thousand 104, pig 103, perudo 75,
chess 10, draughts 12, giveaway 2, corners 20, long and short nardy 10 and 13 (`fuzz`). Live,
ochko with a puppet banker and two bots: a bot stood up in mid-deal, his 100 went to the bank (250
to 350), his seat was free, the turn went on; the fold's paper read Hosta 1000 -> 1200, Taras (who
left) 1000 -> 900, Bohdan 1000 -> 900, 3000 either way.

## 18. Every window ends and gathers its game; chips for the host himself (2026-12-01)

The owner: "check that every window has the option to end and gather the game; the chess board
did not". The chess window has it (the title's second button: the host folds, a seated player
stands up); at the stand's chess board the owner was a watcher of a game a bot hosted, and a
watcher gets neither. Two windows had none: nardy (its title's second button chooses the dice)
and the dice games once a game was on (their table's buttons were shown between games only).
Now nardy's row under the moves (the host's: begin, take the role, clear or remove a seat, the
pose) has "Згорнути гру" for the host and "Встати" for a seated player, where the title has no
button for them -- and no second chooser of the dice, which the title has; the dice window keeps
its table panel ("Стіл": the role taken, the pose, standing up, folding) under the game's own
panel while a game is played, dice poker's under its moves in the panel they share.

The owner, the same night: "the host has no way to give himself chips, he sits down with none".
The cards' window gives chips to the seat whose plate the host picks, and his own plate is no
button; between deals the chips row now names the host himself when he picked nobody ("Фішки
для: <name> (ви)"). The dice window had no chips at all, though dice poker and high roll are games
for chips (the boards-and-dice design) and its mockup has the row (an amount and its button in
the table's panel): between games the host there lets in the first who asks to sit, or gives him
the chips he asked for ("Впустити"/"Дати фішки", "Відмовити"), else gives chips to himself; a
seated player asks for chips; the line by the panel's title says for whom, or the player's own
chips. Seen on the stand: the cards' row "Фішки для: Survivor (ви)" with the amount and "Дати
фішки" under "Ваші фішки: 0 (занесено 0)".

Also: six lists of arguments held two `ToString()` calls (the dayz-modding skill: the first may
arrive holding the second's value) -- the sleights' counter, the dealer's, corners' progress,
nardy's seat line, thousand's hint, the loaded die's answer; each value is a local first now.

The owner asked too whether the throw is limited right ("on a stream a player threw five cards
at once, three should be the most"): three sleights a deal, a throw up to two cards (§6.4 of the
card sharp's design) -- five is within it; the owner: "then the throws work as they should".

Then: "dice poker -- I cannot click another player's name". The dice window's chips went to the
host alone, a plate at the table being no button. Now, between games, the host picks a seat by a
click on its plate on the felt (a second click, or one on his own plate, lets it go) and the chips
row names that seat. The first build stopped the client on a compile dialog: the picking, in
`OZG_GameMenuDice.c`, read `m_DGGeo`, which a later part of the modded class declares
(`OZG_GameMenuDiceGames.c`), and a part sees only the members of the parts before it; it is now
an override in the later part of an empty method the earlier one declares.

Seen on the stand (DayZDiag 1.30.164423, UA client; Claude at the client, the owner too): the
cards' chips row for the host himself; dice poker's chips row and a gift; a plate picked by a
real mouse click ("Фішки для: Taras"); dice poker's panel during a game with "Поза", "Встати
з-за столу" and "Згорнути гру"; nardy's row "Почати партію", "Прибрати гравця", "Згорнути гру",
"Поза: По-турецьки", its "Згорнути гру" opening the fold's question (cancelled); chess with
"Згорнути гру" in its title and none in its row. Not looked at: thousand's, pig's, high roll's
and perudo's table panel during a game (the same code as dice poker's), and an English client.

## 19. A place folds after five minutes; noticing begins after one deal (2026-12-01)

The owner: "by default five minutes for the deck to gather itself, and only one deal as the
number of deals after which one begins to notice marked cards". `IdleMinutes` is 5 (was 30): a
place where no seated player has been present folds into its deck. `NoticeGrace` is 1 (was 5):
the first deal gives no chance of noticing, the second 4 percent (`NoticeStep`), and so on up to
`NoticeMax`. The settings are version 11; a file of an older version that holds the old
defaults, 30 or 5, takes the new ones, and a number an admin chose stays his (the rule version 8
followed for the kit's marks). The two designs' tables say so. On the stand: "migrated games
settings v10 -> v11", the file then holding `IdleMinutes` 5 and `NoticeGrace` 1; the module's
default lines read a fresh settings object (`OZG_VppPane.c`), so they say 5 and 1 without a
change of their own (by the code; the page not opened).

## 20. Published (2026-12-01)

On the owner's word ("push and publish"): OpenZone Games 0.5.2 (Workshop 3845773524, 5 files,
24,402,126 bytes, 00:24:28Z), read back as this upload; before it every one of the pbo's 486
entries matched `32ba64f` (git blob hashes), and afterwards the public listing still carried the
page's whole text. The glue for VPP did not change (0.3): its default lines come from the games'
own settings class. The change note in English and Ukrainian names the key U, folding in every
window, the chips, the two new defaults and the wrong numbers fixed.

## 21. The deck gathered by F, back into the hands (2026-12-01)

The owner: "after I gather the deck with the F interaction, the deck is drawn where I gathered it;
when I move something from the inventory into my hands, the deck teleports into my hands" -- and
"it is the same inventory bug you ignored all this time, blaming it on the dev version". It was:
the desync after a fold in section 16, and after the board folded on 2026-11-26.

Reproduced on the stand with the inventory's sync logs on server and client (`-doLogs -doSyncLog
-doInvMoveLog -doInvHFSMLog`) and the real F, aimed at a mat and chosen with the real wheel (the
bridge's `gather` op runs the server's half alone and did not reproduce it). The server dropped the
deck from the mat to the ground and asked the hands to take it (`OZG_Sessions.ReturnDeck`,
`ServerTakeEntityToHands`); the client took the move to the ground, then refused the take,
`ExecuteHandEventCommandClient | Failed - CanPerformEvent` and `[desync] ... CANNOT do
cmd=HAND_EVENT`, while the server's `ExecuteHandEventCommandServer` said `Success`. The server
held the deck in the hands; the client showed it on the ground, offering "Взять". A retail server
puts that right at the next thing the hands do (the owner's "teleport"); a diag one never does.

Why: an action reserves the hands on the client only (the game's `ActionBase.InventoryReservation`
returns at once on a dedicated server) until the action ends after its animation, and F's own
reservation made the client refuse the take. Fix: `OZG_ActionGather.OnExecuteClient` lets go of the
action's reservation (`ClearInventoryReservationEx`), as the game's own "take into hands" does
before its take. The same F then: `ExecuteHandEventCommandClient | Success`, `HandActionTake`, the
deck in the hands on both sides and nothing on the ground. Folding from the window with the fan in
the hands needed nothing: no action runs there, and the fan's deletion reached the client 33 ms
before the take (`HandEventDestroyed`, then `Success`). The generic fact went into the dayz-modding
skill (items-and-processing.md).

On the way: the stand's eleven old tables folded by themselves at 02:59, five minutes after the
boot -- the new `IdleMinutes` (section 19) at work; their decks lie where the tables stood.

## 22. The deck stays on the ground, exactly on the place's spot (2026-12-01)

The owner asked next whether folding from the window "worked before" by logic or by timing --
"because we test on a local server where everything is fast, and a real one has ping". On the
server it was logic: the fan is deleted and the deck dropped in one tick, the take sent a tick
later (the game defers a server's hand event). On the client only the network's order held it: the
drop and the delete are one kind of message, the take a player's sync juncture, another, and
nothing proves the engine keeps them in order; the 33 and 40 ms on the stand are a machine without
ping. The same was true of F after section 21's fix.

A take by the folder's own client was built and measured that night (the server naming the deck,
the client asking for it the game's way, `PredictiveTakeEntityToHands`, once its own picture
showed the deck on the ground, the hands empty and its action ended): it held even with the order
reversed on purpose. Then the owner: "in short, we do not put the deck into the hands at all, we
just leave it on the ground; the players pick it up themselves" -- and "make sure it stays EXACTLY
ON THE TABLE'S SPOT, not two or three metres off". So nothing takes the deck now:
`OZG_Sessions.ReturnDeck` drops it out of the place onto the place's own transform, and a deck made
anew for a place that held none (`GiveDeck`) is made there. `PinTo` then puts a deck more than 5 cm
off the spot back onto it and onto the surface under it (the engine sets a thing it makes aside
when somebody stands close: the game's paper, two metres, on 2026-11-30). Section 21's
`OnExecuteClient` and the client's take are gone; the confirmations of folding a board and a can
say the board or the can "lies where the game was", no longer "comes back to your hands"
(`STR_OZG_BWIN_FOLD_TEXT`, `STR_OZG_DWIN_FOLD_TEXT`).

Measured on the stand (positions from the server; the place's own position before the fold):

| how | who stood where | the place | the deck after |
|---|---|---|---|
| fold from the window, the host seated with the fan | 1.16 m off | 6107.600 107.550 6055.000 | 6107.600 107.541 6055.000 |
| "Gather the deck" (the server's half of F) | on the place's centre | 6110.400 107.550 6057.800 | 6110.400 107.541 6057.800 |
| the same, a place that held no deck (stand op `lay bare=1`) | on the place's centre | 6112.400 107.550 6059.600 | 6112.400 107.541 6059.600 |

Every deck on the spot to the millimetre across, 9 mm under the place's origin, on the ground; the
hands empty on the server and on the client, the client's picture the same (the deck at the
player's feet). `PinTo` never had to move one. The decks of earlier runs lay on their spots after a
restart too.

The verdict of the run with the client's take said "fail" for six `NULL pointer to instance`: each
the game's own diag-only line (`dayzplayerinventory.c:670` and `:735`, `#ifdef DIAG_DEVELOPER`, the
unregistered `PluginInventoryDebug`) around a juncture take, each followed by `juncture needed and
acquired` and `ExecuteHandEventCommandServer | Success`: the stack and the outcome were read before
putting it down to the stand. The runs of the deck left on the ground passed clean.

