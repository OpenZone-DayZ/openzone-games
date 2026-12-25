# A card, a die and a deck handled in the hands: design and record

2026-12-24 to 26. The owner's words (chat, 2026-12-24, Russian; here in English): "when you are
done, animations are to be made still: a twirl of the card and of the die in the hand while it
is inspected; also an animation of shuffling the deck in the world, as an option of its own,
just for flavour (when the deck is in the game and not laid out); and an animation of twirling a
card in the hand, just for flavour too."

The stand: NHChernobyl, diag 1.30.164484.

## 1. What there is

| in the hands | the action | begins, ends | stances | what is seen |
|---|---|---|---|---|
| a card | "Study closely", as before | held, `StudySeconds` (5 s) | standing, crouched, lying | the card held by its two ends before the eyes and spun by the index finger: its face and its back in turn |
| a die | "Study closely", as before | the same | the same | the die in the finger tips, turned a quarter at a time; in six quarters each face has stood forward once |
| a card | "Twirl the card" (new) | a click, a click | standing, crouched, walking | the card spun by the index finger again and again, one and a half to two and a half turns at a flick |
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

The same events sound: the deck's config names a sound for each (`AnimEvents`): a pack dropped, in
three takes, and the last pack with the deck knocked square twice (`tools/make_sounds.py`,
`art/sounds/SOURCES.md`). With no event for 0.9 s, or with the deck out of the hands, the client
takes the left hand's packs away and shows the deck whole (`OZG_ShuffleShow.c`).

A deck of another mod with a model of its own is shuffled whole: the hands move, no pack does.

## 3. The clips

`tools/make_hand_clips.py` makes all thirty and the three sets. A pose is said as the holder sees
it: where the thing's middle is from the first-person camera, how its axis leans, how far the palm
looks away. Two-bone IK brings the hand there, a solver bends the fingers until their pads touch
the thing, and the tool prints how far each wrist is bent.

- To move a thing: `CARD_AT`, `DIE_AT`, `PLAY_AT`, `SHUFFLE_AT` (metres to the right, up, ahead of
  the eyes, by stance). To change the tempo: `flicks`, `quarter`, `lifts`, `loop` in `PLAYS`.
- The head bows over the thing (`look`): this is for those who watch. The holder's own camera goes
  with the head's place and not with its turn.
- Standing and crouched the clip is laid over whatever the body does; lying down it is the game's
  compass clip with the right arm made anew.

After a change: run the tool, build, look at it on the stand.

## 4. Checked

On the stand, 2026-12-25 and 26, filmed and looked at frame by frame:

| what | result |
|---|---|
| the twirl, own view: standing, crouched, walking | the card turns, the index finger flicks it |
| the study of a card and of a die, own view: standing, crouched, lying | ends by itself after 5 s; the server's log says what was studied |
| the shuffle, own view: begun standing, crouched in the middle, ended | goes on through the change of stance |
| the shuffle in third person, walking aside and turning | goes on |
| the shuffle and the twirl of another character, from outside | hands before the chest, the head bowed over the thing, the packs move |
| the stalkers' deck | its own back on the packs of both hands |
| the click that ends it, in the middle of a lift | both hands come together and go down, nothing jumps |
| the deck dropped in the middle of a shuffle | the left hand's packs are gone at once, the deck on the ground is whole |
| a board, a can of dice in the hands | no "Shuffle the deck" |
| the place for the deck being chosen | no "Shuffle the deck" either, only "Choose placement" |
| a server with CF, the core and this mod alone (no animation mod, no VPP) | the same as with SFP and its animation graph |
| the sounds (a line printed for every one that starts, not kept) | one at each of the six moments, with its length; of the first, all three takes come up |
| the action's lines, UA and EN | as in the table above |

Server and client verdicts: no error, no warning.

Not tried: several living players watching each other; the retail server. The sounds were not
judged by ear.

**To try it by hand** (chat of the stand): `!ozg deck`, the deck in the hands, the wheel to "Shuffle
the deck", a click; a click again ends it. A card out of the deck into the hands: a click twirls
it, the button held studies it. `!ozg die`: the button held.

The Workshop item is still 0.9, without this.
