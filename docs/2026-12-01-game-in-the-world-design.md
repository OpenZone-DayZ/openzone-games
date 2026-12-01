# The game in the world -- design

Date: 2026-12-01. The owner's words, in this order (chat, Russian; here in English):

1. "Now let's work on the deck, the chess board or the dice changing their look in the
   world while a game is played there."
2. Asked whether the world shows the game's real state or just that a game is on: "the
   players' cards are in their hands, aren't they? Let's pass on the game's real state, but
   the cards are the fan in the players' hands. And let's make a setting 'show the real
   cards in the hands', on by default: then the cards in a player's hands are the same as in
   the game, and one can peek."
3. "And how big a load on the server and the clients is showing the real state?" --
   answered with the numbers in §2.
4. "Let's make this optional too: both variants, 'just a game is on' and 'the real
   state'."
5. "It would be good to tie some animations to a move: a die thrown, a piece or a
   draughtsman moved, a card thrown onto the table."
6. "Repainting 8 pictures when the hand changes -- and if there are more cards?" -- a fan
   of 16 places: "yes, 16 is ok".
7. "And do not forget that the matching models of the cards, draughtsmen and pieces must
   be drawn."
8. "The angle between the cards -- can it not be variable, by how many cards are in the
   hands?" -- the rule of §4.4: "yes, variable".
9. "Also, at a sleight, if it rolled that you were caught, some quick animation is needed
   too."

This takes up phase 6 of the boards and dice design ("the game in the world", §12 there),
put off on 2026-11-27, and the card games' "cards in the world" of the first design.

## 1. In short

- **Two looks of a game in the world**, a server setting: "a game is on" and "the real
  state" (word 4). Parts 2 and 3.
- **The cards a player holds are his fan** (word 2). With `RealCardsInHands` on (the
  default) the fan shows his real cards, so whoever stands behind him can peek; off, it
  shows what it shows now. Part 1.
- **What is drawn is the set's own models** (word 7): the deck's own look, a card of
  another deck in its own; the classic or the stalker pieces and draughtsmen; the dice of
  the can in play.
- **Moves seen in the body** (words 5, 9): a die thrown, a piece moved, a card thrown on
  the table, and a quick tell when a sleight shows. Part 4.
- **Built one part at a time**, each with its own plan and checked on the stand:
  1. real cards in the fan;
  2. the boards and the dice in the world, in the two looks;
  3. the cards on the table, in the real state;
  4. the animations of a move, after a probe.

Parts 2 to 4 are designed in full when their turn comes; §5 holds what is decided of them
already.

## 2. The load (word 3)

Nothing of it is a new networked thing in the world, and nothing is written to the world's
storage.

- **Server**: the game's state is there already; a place keeps a short line of numbers
  besides (a chess position is 64 squares of 4 bits, eight numbers; nardy about five; a
  throw of dice one; a fan's real cards six), changed at a move or a deal, a few times a
  minute.
- **Network**: those numbers are synchronised variables, which the game sends only to the
  players near the thing, and only when they change: tens of bytes a move.
- **Clients**: the pieces, the dice and the table's cards are each client's own objects,
  as the seats' marks are now; the server does not know them. They are set when somebody
  comes near and at a move, never every frame. A classic chess piece is 260-640 triangles
  (a set about 15 000, less than one character); a stalker piece up to 4 000 (a set about
  100 000, two or three characters) -- so the pieces are drawn only near (§5.1). The fan's
  real cards are a repaint of its pictures when the hand changes.

What would be heavy, and is not done: every piece a real server object (32 networked
things a board), or anything recomputed every frame.

## 3. Words

| word | meaning |
|---|---|
| fan | `OZG_Hand`, the cards a seated player holds, in his hands while he has cards |
| place | the laid-out game: the mat with a deck, the open board, the can on its felt |
| look | a deck's art (`OZG_DealCard.Look`): the classic, the stalkers'; a card keeps its own |
| real state | what the game's view shows everybody: the position, the last throw, the table |

## 4. Part 1: real cards in the fan

### 4.1 The setting

`RealCardsInHands` in `OZ_Games_Settings.json`, 0 or 1, **1 by default**. The settings
become version 12; a file of an older version takes 1. `Validate` makes anything but 0 a 1.
It is the server's alone: what it decides is what the server sends, so a client is not
told it. The module "Ігри" of VPP gets a tick for it on its settings page, beside
`DebugLog`; the glue then goes out with the games.

### 4.2 What the fan shows

- **His cards, in the window's order**: durak's sorted as its window sorts them (by suit,
  the trumps last, low to high); a later game's in the order its view gives.
- **Each card in its own look**: a card of another deck shows its own back and its own
  face, as in the window.
- **Up to 16 cards**; a hand of more shows its first 16 in that order (a thick fan hides
  the rest).
- **No marks** on the backs: a mark is seen only in the window, by whoever knows it.
- **Off** (`RealCardsInHands` 0): the server sends no faces at all; the fan draws the
  faces it draws now (a hand drawn by its own network number, the same on every client).

### 4.3 How it reaches the clients

- **Server** (`OZG_Session.Fans`): beside the count, the card games give the seat's hand
  in the window's order with each card's look (a new `OZG_Game` method, default empty,
  done once in `OZG_CardGame` on `HandList` and `LookOf`). The fan packs a card into 8
  bits -- the face (0-53: the 52 and the two jokers; 63 none) and the look (2 bits) --
  three cards to a synchronised number, six numbers for sixteen cards, and marks itself
  dirty only when they change.
- **Client** (`OZG_Hand.OZG_Show`): on the synchronised numbers, every card's back in its
  look's sheet and its face in its own picture; with no faces sent, today's draw.

### 4.4 The model and the angle

The fan becomes **16 places** (`models/src/hand.py`, `CARDS = 16`), all built standing
straight up; each place turns about the fan's pivot, where the fingers hold it, by an
animation of its own (`slot1`..`slot16`, the game's user animation sources, as the
compass's cover and the storage's lids). The model gets a skeleton of one bone a place, an
axis in its memory, and `model.cfg` animations of -90..+90 degrees.

Each client sets the angles itself, from the count it already has, with
`SetAnimationPhase`: nothing more goes over the network, and every client works out the
same fan. The rule (word 8): **12 degrees between neighbours while the fan fits in 120
degrees; past that, 120 degrees shared out** -- 6 cards 60 degrees, 8 cards 84 (as now),
11 cards 120 at 12, 13 cards 10 each, 16 cards 8 each. The cards in use are the first N
places, centred on the pivot whether N is odd or even.

**A probe first**: the mod's first model with moving parts, and an item in the hands. If a
turned place does not turn in the hands, the fallback is two or three fixed layouts in one
model, switched by the count through `simpleHiddenSelections`.

The wider fan is looked at in every pose -- standing, cross-legged, legs out, at the
campfire, squatting -- against the grips.

### 4.5 Checked on the stand

- durak with bots: the faces on a fan are the hand in its holder's window, in its order;
- a bridge hand of 13 and a durak hand of 20 (its first 16);
- a card of another deck in a hand: its own back and face;
- `RealCardsInHands` 0: the faces of today;
- the angles for 2, 6, 8, 11, 13 and 16 cards; the fan in the five poses;
- English and Ukrainian are untouched (no words in the world), the VPP tick in both.

## 5. Parts 2 to 4: decided so far

### 5.1 The boards and the dice in the world (part 2)

- `WorldLook`, a server setting: "a game is on" or "the real state" (word 4). Which is the
  default is the owner's to say when this part is designed; until then "the real state".
- The real state: the position on the board (every piece and draughtsman of the set's own
  model on its square or point) and the dice of the last throw, as each client's own
  objects, set from the line the place keeps (boards and dice design §12). Drawn within
  some 15-20 metres only (§2).
- "A game is on": the pieces in their starting position, the dice beside the can; set
  once, not at moves.

### 5.2 The cards on the table (part 3)

In the real state the cards played to the table lie on the mat: durak's attacks and
defences, its stock and trump; hold'em's board; preferans's and bridge's trick and talon.
Read off word 5 ("a card thrown onto the table"); the owner's to overrule.

### 5.3 The animations (part 4)

A die thrown, a piece or a draughtsman moved, a card thrown on the table, and a quick tell
when a sleight shows (its first roll, card sharp's design §6). The mod has clips of its
own already (the fan's poses, the squat); what plays a short movement over a sitting
gesture or the squat is not known yet: a probe on the stand comes before the design.

## 6. Decided here, the owner's to overrule

- No marks on a fan's backs in the world.
- A fan of more than 16 cards shows the first 16 in the window's order.
- The world's look defaults to "the real state" (§5.1).
- The cards on the table are part of the real state (§5.2).
