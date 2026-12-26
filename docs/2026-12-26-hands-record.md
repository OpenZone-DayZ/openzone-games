# A card, a die and a deck handled in the hands: design and record

2026-12-24 to 26. The owner's words (chat, 2026-12-24, Russian; here in English): "when you are
done, animations are to be made still: a twirl of the card and of the die in the hand while it
is inspected; also an animation of shuffling the deck in the world, as an option of its own,
just for flavour (when the deck is in the game and not laid out); and an animation of twirling a
card in the hand, just for flavour too."

On 2026-12-26 he looked at them on the stand and turned both of the card's down, saying what they
are to be: "to study closely is to take the card by its lower right corner and rock it gently, to
turn it over slowly to its back, to 'explore' it and 'peer into' it, moving the wrist; to twirl
is to take the card by its middle and spin it in the horizontal plane, now and then speeding it
up with the little finger". The sound of the shuffle he called disgusting: free recordings were
to be found, for him to choose from. What follows is the second version, which he accepted.

The stand: NHChernobyl, diag 1.30.164484.

## 1. What there is

| in the hands | the action | begins, ends | stances | what is seen |
|---|---|---|---|---|
| a card | "Study closely", as before | held, `StudySeconds` (5 s) | standing, crouched, lying | the card held by its lower right corner, rocked before the eyes and drawn nearer, turned over slowly by the wrist, its back looked over the same way, turned home |
| a die | "Study closely", as before | the same | the same | the die in the finger tips, turned a quarter at a time; in six quarters each face has stood forward once |
| a card | "Twirl the card" (new) | a click, a click | standing, crouched, walking | the card held by its middle, between the thumb and the middle finger, turning flat over the palm; it slows down, and twice in 4.8 s the little finger pushes a long edge on |
| a deck of cards | "Shuffle the deck" (new) | a click, a click | standing, crouched, walking | an overhand shuffle: the right hand lifts the deck out of the left five times, each time a pack stays there; then it takes the whole again and knocks it square |

How the words were read:

- **"The deck in the game and not laid out"** is the deck as a thing in somebody's hands. A deck on
  the mat is not shuffled in the world; its game plays the sound of a shuffle, as before.
- **Flavour** means that nothing comes of it: no roll, no cooldown, no setting. The cards of a
  shuffled deck stay in the order they were in, and a game shuffles for itself anyway.
- **Only a card is twirled.** A die has its turning in "Study closely".
- "Study closely" is offered while `Cheating` is 1, as before; the twirl and the shuffle always.

A sprint, a jump, raised hands, a hit and the thing leaving the hands end either, as they end the
game's own actions. A board and a can of dice are decks to the scripts too and are not shuffled.

## 2. How it works

**The thing turns with the clip.** The game hangs a held item on the bone `RightHand_Dummy`; a
clip that keys that bone moves the item, on every client alike. No script turns anything and
nothing goes over the network but the action itself.

- The card, the die and the deck each have an animation set of their own (`anims/ozg_card.asi`,
  `ozg_die.asi`, `ozg_deck.asi`), whose parent is the game's set for a thing held in one hand; it
  names our clips in the slots of the game's "view compass" (the study) and "open the item" (the
  twirl, the shuffle). `OZG_Hand.c` registers them.
- `OZG_Flourish.c`: the two new actions. Both are the game's continuous action without an end; the
  second click asks the action manager to end it, as releasing the button does for a held one.

**The deck is six packs.** Its model is cut into six packs 3 mm thick (`models/src/deck.py`), each a
hidden selection, so the item can show some of them. In the left hand a client hangs a second deck
of its own (`OZG_ShufflePack`, local) on `LeftHand_Dummy` and shows the packs that stayed there.
The clip says when: an event at every moment the right hand is down (`SoundWeapon`, 790101 to
790106: so many packs are in the left hand; 790100: the deck is whole in the right one). At those
moments the clip keeps both hands' things in ONE place, so nothing jumps as a pack goes over.

With no event for 0.9 s, or with the deck out of the hands, the client takes the left hand's packs
away and shows the deck whole (`OZG_ShuffleShow.c`).

The clip sounds by events of its own (790111 to 790116), for which the deck's config names the
sounds (`AnimEvents`). A pack is heard drawn out before it is heard to land, so each of the five
begins 0.32 s before the hand is down; the sixth is the deck knocked square, twice. They are cut
out of a recording under CC0, VKProduktion's "Shuffling cards 01", which the owner chose of seven
(`tools/make_sounds.py`, `art/sounds/SOURCES.md`): three sounds for the packs, two takes of each,
so that no take is heard twice running.

A deck of another mod with a model of its own is shuffled whole: the hands move, no pack does.

## 3. The clips

`tools/make_hand_clips.py` makes all thirty and the three sets. Every pose says where the thing's
middle is from the first-person camera (metres to the right, up, ahead of the eyes, by stance),
and two-bone IK brings the hand there.

- **The card** is led by the wrist, so its poses are said the way a body has them: that place, then
  the elbow's way, the forearm's turn, the wrist's bend and its lean (`FACE`, `BACK`, `FLAT`).
  Whatever lies between two such poses is a pose a hand goes through too. How it lies in the
  fingers: `CORNER` and `MIDDLE`, with their places. The study: `turns`, `turn` (when it goes over
  and how long that takes), `rock`, `peers`; the twirl: `strokes`, `slow`.
- **The die and the deck** are said by how they lie before the eyes: `DIE_AT`, `DIE_PHI`;
  `SHUFFLE_AT`, `SHUFFLE_LIE`, and the elbows' ways, `SHUFFLE_POLE` and `pole_left`. The tempo:
  `quarter`, `lifts`, `loop`. The left hand under the deck: `CRADLED`, its thumb `CRADLED_THUMB`,
  and `SLANT`, `TURN`, `CRADLE`, how the deck lies in it.
- The head bows over the thing (`look`): this is for those who watch. The holder's own camera goes
  with the head's place and not with its turn.
- Standing and crouched the clip is laid over whatever the body does; lying down it is the game's
  compass clip with the right arm made anew.

After a change: run the tool, build, look at it on the stand.

**The shuffle's left wrist.** The owner saw it "strangely twisted", and it was: measured against the
left arm in 304 poses of the game's own item clips, standing.

| the left arm | as it was | the game, 5 to 95% | now |
|---|---|---|---|
| the forearm turned palm up, from the thumb on the upper arm's side | 143 to 152 degrees | up to 95 (123 at 1%) | 99 to 108 |
| what is left of that turn at the hand's own bone | 72 to 78 | -6 to 23 | 10 to 11 |
| the elbow's hinge in the forearm's own frame (90: along the bone's Z) | 110 standing, 92 crouched | 79 to 99 | 90 |

The deck lay square across the palm, and so it could be shown to its holder only with the forearm
wrung round. Now its length goes slantwise over the palm, as one holds a deck; nine tenths of the
forearm's turn are in its roll bone, as in the game's clips, and the elbow's hinge is the bones'
own axis (`put_arm`). The fingers were set anew round it, by their thickness: they go no deeper
than 1.8 mm into a pack at any moment of the loop. The right arm was within the game's bounds and
stayed as it was.

## 4. Checked

On the stand, 2026-12-25 and 26, filmed and looked at frame by frame:

| what | result |
|---|---|
| the twirl, own view, standing and walking | the card turns flat over the palm, the little finger pushes it on |
| the study of a card and of a die, own view, standing | ends by itself after 5 s; the server's log says what was studied |
| the shuffle, own view: begun standing, crouched in the middle, ended | goes on through the change of stance |
| the shuffle in third person, walking aside and turning | goes on |
| the shuffle and the twirl of another character, from outside | hands before the chest, the head bowed over the thing, the packs move |
| the stalkers' deck | its own back on the packs of both hands |
| the click that ends it, in the middle of a lift | both hands come together and go down, nothing jumps |
| the deck dropped in the middle of a shuffle | the left hand's packs are gone at once, the deck on the ground is whole |
| a board, a can of dice in the hands | no "Shuffle the deck" |
| the place for the deck being chosen | no "Shuffle the deck" either, only "Choose placement" |
| a server with CF, the core and this mod alone (no animation mod, no VPP) | the same as with SFP and its animation graph |
| the sounds: the game's own output recorded and searched for the mod's files | all six in a loop, in their order, each within 20 ms of its moment |
| the action's lines, UA and EN | as in the table above |

The owner, playing himself, 2026-12-26: the card's two, "the animations are fine"; the shuffle with
the new left hand, "yes, that will do"; crouched, "everything is fine"; the sound, "it was normal";
the build that went out, "everything works".

In the server's and the client's logs nothing of the mod. Not tried: several living players
watching each other; the retail server; the card's new study lying down (its released clips were
drawn frame by frame outside the game: right).

**To try it by hand** (chat of the stand): `!ozg deck`, the deck in the hands, the wheel to "Shuffle
the deck", a click; a click again ends it. A card out of the deck into the hands: a click twirls
it, the button held studies it. `!ozg die`: the button held.

## Published

On the owner's word ("if everything is ready, it can go to git and to the Workshop", "let us bump
it to 1.0" and, after playing the finished build on the stand, "release it"), on the morning of
2026-12-26: `165d32b`, `46cc35f`, `dc2ee96` and the release commit `ea48764` pushed (from
`8275e30`), this record after them; OpenZone Games 1.0 (Workshop 3845773524, 5 files, 25,770,580
bytes, 09:03:21Z), read back as this upload. The four fixes of 2026-12-25
(`2026-12-25-dice-points-and-next-deal-record.md`), on GitHub since that day, go out with it.

Built from a clean checkout of `ea48764`, not from the working tree, which holds another session's
body moves, not yet committed. Every one of the pbo's 538 entries is the same as in that commit
(git blob hashes), the signature is good, and this very build is the one played on the stand.

The page: "every sound is the mod's own" was no longer true and gave place to a line about the card
and the deck in the hands; 7955 bytes, read back equal to the file. The change note, in English and
Ukrainian, names what is new since 0.9: the dice's points, the pits of Thousand, the host's own
chips, the flights, the next deal and the pause, the hands.
