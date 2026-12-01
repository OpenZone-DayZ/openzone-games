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
10. With part 1 planned: "wait, and the real state of affairs on the table?" -- the cards
    on the table (§5.6).
11. "Let's put everything into one plan."
12. On §5 and §6 as proposed in the chat: "write the plan and start right away".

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
- **Built in four parts, in one plan** (word 11), each checked on the stand:
  1. real cards in the fan;
  2. the boards and the dice in the world, in the two looks;
  3. the cards on the table, in the real state;
  4. the animations of a move, after a probe.

Parts 2 and 3 are designed in §5, part 4 in §6.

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
  100 000, two or three characters) -- so the pieces are drawn only near (§5.3). The fan's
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
  done once in `OZG_CardGame` on `HandList` and `LookOf`). The fan packs a card into 10
  bits -- the face (0-53: the 52 and the two jokers; 63 none) plus the look times 64 --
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

## 5. Parts 2 and 3: the game on its place

### 5.1 What the world shows

- **The real state is what a watcher's window shows**, never more. The line (§5.2) is made
  from the game's public view, the text the session sends a watcher. So a hand, perudo's
  dice under the cups, or a talon face down stay hidden in the world as they are in the
  window.
- `WorldLook` in `OZ_Games_Settings.json`: 1 for the real state (the default), 0 for "a
  game is on". It arrives in settings version 12 with `RealCardsInHands` (§4.1): a file of
  an older version takes 1, and `Validate` makes anything but 0 a 1. The VPP module gets a
  tick for it beside the fan's.
- **"A game is on"**:
  - a board shows its game's starting position, turned as in §5.4, and keeps it to the end;
  - the dice lie beside the can;
  - a card game shows the deck on the mat as now (only the fans show the game).
- **Nothing is drawn while the place has no game going** (the lobby). A deal that ended
  keeps its last picture until the next deal or the fold.

### 5.2 The line on the place

- `OZG_Place` gets 16 synchronised numbers of 30 bits each, `m_OZG_W0`..`m_OZG_W15`, and
  `m_OZG_WKind`, which says what they hold. The server sets them in the session's `Pulse`,
  which runs at every change, from the public view. It marks the place dirty only when they
  changed.
- `OZG_WorldLine` (3_Game) writes and reads the numbers as a stream of small values. No
  value is split between two numbers. What each kind holds is in §5.8; what does not fit is
  not drawn.
- **A seat's direction**: the direction from the place's middle to the seat, in the place's
  own frame, in 6 bits (5.6 degrees). It is sent for the kinds that lay things towards a
  seat.

### 5.3 How a client draws it

- **What is drawn when.** `OZG_WorldShow` (4_World) runs on every client:
  - each place within 20 metres of the camera is drawn;
  - a place farther than 25 metres is cleared, and a place deleted or out of the network
    bubble is cleared at once;
  - a place is drawn again when its line or its transform changed; this is checked twice a
    second.
- **Show classes.** Every piece, die and card drawn is a local object of a show class:
  - scope 1, like the seats' marks (`OZG_SeatMark`): not takeable, no actions, no vicinity
    icon;
  - `CanBeActionTarget()` false. The action cursor's ray skips such a hit and takes the next
    one (actiontargets.c:267). So the mat, the board and the can keep their actions with
    pieces on them, and the models need no copies without geometry.
- **One show class per model**, `OZG_Show_<model file name>`: `OZG_Show_ozg_chess_k`,
  `OZG_Show_ozg_chess_stalker_wq`, `OZG_Show_ozg_disc`, `OZG_Show_ozg_disc_faces`,
  `OZG_Show_ozg_die`, `OZG_Show_ozg_card`. The textures and materials are read from the
  item class it stands for, so a piece or a card of another set looks as its own item does
  (word 7).
- **Where things lie.** In the place's frame, at the height of its surface: board 0.025,
  felt 0.006, mat 0.004, the ground beside them 0.

### 5.4 Boards

- **The board turns to White.** When a game begins, the server turns the board place by
  quarter turns about its own up axis, so that its White edge (-Z) looks at White's seat.
  This holds for chess, draughts, corners and nardy's White. A square board turned by
  quarter turns keeps its footprint, its seats and its fold spot.
- **Chess, draughts, corners.**
  - Every piece stands on its square in its set's model: square centre
    X = -0.1225 + 0.035 * file, Z = -0.1225 + 0.035 * rank, Y = 0.025.
  - A knight looks towards the other side.
  - A draughts king is drawn as in the window: two discs stacked in the classic set, a disc
    turned over in the stalker set.
- **Nardy.**
  - The discs are drawn at 0.7 of their size, 21 mm, since a point is 22 mm wide.
  - On a point they lie from the edge inwards, five in a row; the sixth goes on top of the
    first.
  - The bar's discs lie on the bar, each side's in its own half.
  - The discs borne off lie in a row just outside the board, along their owner's edge.
  - While the player to move has thrown, his two dice lie faces up in the middle of the
    board's right half.
- **A board sleight** is drawn as the moved piece: the board did change.

### 5.5 Dice

- Each seat's last throw is drawn as the seat's plate in the window shows it, so perudo's
  dice stay hidden until the reveal.
- Each die has the look it had when thrown.
- The dice lie in front of their seat, on the line from the felt's middle to the seat:
  - 0.23 m out, past the felt's corner;
  - across that line, 20 mm apart;
  - the face up, turned a little by an amount fixed by the seat and the die, so it does not
    jitter.
- **"A game is on"**: the can's dice lie in a row beside the can on the felt, with the same
  faces for the whole game.

### 5.6 Cards on the mat (the real state)

**The mat.** 0.50 x 0.35, its surface at 0.004; the deck's spot at (+0.12, 0), turned
10 degrees.

**A card.** Each card is a show object of the single card's model, with its face and back
pictures (`OZG_Decks.CardFaceAt`, `CardBackAt`).

**A pile** (durak's stock, a later game's stock).
- Face down at the deck's spot, one card drawn for every two, a millimetre apart.
- The mat's deck block is hidden while a pile lies there.

**Durak.**
- The trump lies face up under the stock, crosswise.
- The pairs lie face up in the middle, in two rows of three, each defence on its attack
  turned 15 degrees.
- The discard pile lies face down, crosswise, at the mat's other end.
- A hand laid open (show-hand) lies in front of its seat.

**The later card games**, drawn from the view's zones.
- Hold'em's board: face up in a row.
- The talon: face down, or face up while the view shows it.
- The trick: face up in the middle, each card pushed 5 cm towards the seat that laid it.
- The muck and the discards: a pile at the discard's spot.
- A seat's open cards (bridge's dummy, a showdown, an open whist): in a row in front of
  that seat.

### 5.7 A fix the drawing needs

The stalker disc has its top cap twice, and the two flicker; `disc.py` loses one.

### 5.8 What a line holds

A card is 10 bits: its look times 64 plus its face (`OZG_Cards.FaceCode`; 62 is a back).
A die is 6 bits: its face (0 for none) times 8 plus its look (the six die looks of
`OZG_BoardRead.DieLookOf`).

| kind | holds |
|---|---|
| chess, draughts, corners | the looks of the 15 faces (1 bit each, 1 = stalker); 64 squares of 4 bits, in the kind's own letters; the last move's two squares (7 bits each, 127 none) |
| nardy | the looks; 24 points of 5 bits (count + 15); the bar and the off, 2 x 4 bits each; thrown (1 bit); two dice |
| dice | how many seats (3 bits); for each seat its direction (6), how many dice (3), and the dice |
| dice at rest | how many dice (3); the dice |
| durak | the seats' directions; the stock's count (6) and its top's look (4); the trump (a card); the discard's count (6); six attacks and six defences (a card each, 63 for none); the open hands |
| a later card game | the seats' directions; then each zone: its kind (3 bits: board, talon, trick, pile, stock), its count (5), and each card with the seat that laid it (4 bits, 15 none); then the seats' open cards |

All of it fits in 16 x 30 = 480 bits. Chess takes 290; bridge's trick and dummy about 210.

## 6. Part 4: the animations (a probe first)

- **What moves** (words 5 and 9): a die thrown, a piece or a draughtsman moved, a card
  thrown on the table, and a quick tell when a sleight shows.
- **In the world**, the show objects (§5.3) draw the moves, each client on its own, from
  the change of the line (the last move is in it):
  - a piece slides from its square to the new one;
  - a card flies from the seat to its spot;
  - a die rolls out.
- **The body.** The mod has clips of its own (the fan's poses, the squat). What plays a
  short movement over a sitting gesture or the squat is not known yet. So a probe on the
  stand comes first: a hand's reach and a toss over the seated poses. Its result goes to
  the owner before the moves are designed.

## 7. Decided here, the owner's to overrule

- No marks on a fan's backs in the world.
- A fan of more than 16 cards shows the first 16 in the window's order.
- The world's look defaults to "the real state".
- The cards on the table are part of the real state.
- The real state is the public view: nothing a watcher's window hides.
- The board turns to White at the start of a game.
- A place is drawn within 20 m and cleared beyond 25 m.
- What does not fit in the line is not drawn (an open hand on a crowded durak table).
