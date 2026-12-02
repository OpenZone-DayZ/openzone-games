# Pieces in flight, the draughts king, the stalker set's shapes, durak's pause and journal: record

2026-12-02. The owner's words (chat, Russian; here in English):

- "The 'shadow' of the figures on the chess board with the stalker figures must be made more
  distinct."
- "When cards are beaten off, in durak for instance, and nobody can throw in after the beat,
  the cards go straight to the discards and one cannot tell what beat them."
- "Durak's journal must show not every move but just the current bout; once the cards went
  to the discards it must clear -- a mechanic for the players to remember the cards, not to
  read them."
- "In draughts, when a man takes several pieces at once, no animation of the successive moves
  plays: the man appears at once where it ends. In general, draughts, chess and nardy need an
  animation of the pieces' flight, on the board's UI itself."
- Then: "Durak: what beat it is seen before the discards -- make a pause of three seconds, and
  make that pause a setting in VPP."
- And: "In draughts the board shows not the turned-over king, as the model is, but a man on a
  man."

The stand: NHChernobyl, diag 1.30 (`E:\dayzmod\testserver\games-nh`), the client in the
"Russian" slot (the Ukrainian texts) at 1920 x 1080 and in English at 3840 x 1600. Published
the same morning as 0.7 (below).

## What is built

One commit, the one that carries this record (before it `f8798a6`).

### The stalker set's shapes

Every stalker figure stands in the classic piece's shape drawn dark behind it: the shape tells
which piece the figure is. It was 36% dark (the canvas's); it is 62% now
(`OZG_GameMenuBoard.c`, `BWPieceAt`), chosen from an offline preview of 36, 60 and 70% and of
55% with a light rim. The shape rises with its figure when the piece flies.

### The draughts king

A king of the classic set is the disc turned over, its crown up, as the piece in the world --
no longer a second disc 14 units over the first. `models/src/sprites.py` renders the disc model
turned over about its width (`wDK`, `bDK`, 128 px, in `art/pieces/classic/`; alone with
`-- kings`), `tools/make_board_art.py` packs them into `ozg_pieces_classic`. The stalker set's
discs have their own king pictures and did not change.

### Pieces in flight

The board's window (chess, draughts, giveaway; corners shares the field) and nardy's lay every
piece where it rests and then carry the pictures of what moved off their rests and back
(`OZG_PieceFlight` in `OZG_Flights.c`; the planning and the drawing in
`OZG_GameMenuBoard.c` and `OZG_GameMenuNardy.c`):

- **The move the server tells** (`Last`) flies its own way: square by square, a capture of
  several squares stopping on every square it lands on. A leg takes 0.2 s and 0.0006 s for
  each unit of its length, at most 0.45 s; the piece rises 10 units and 0.14 a unit of the leg,
  at most 46, and grows 8% at the top, its shadow staying on the board; in the air it is drawn
  over every other piece.
- **A piece taken** is laid again where it stood, under the others, and fades in 0.25 s as the
  flier passes over it; one the flier does not pass over (a plain capture, en passant) fades
  as the last flier lands.
- **A pawn promoted, a man crowned**: the piece flies as it was and turns into its new picture
  in 0.1 s as it lands.
- **Anything else that moved** (a castling's rook, a sleight) flies straight from the nearest
  square the same kind of piece left; a piece from nowhere comes in, in 0.25 s.
- **Nardy**: a disc from point to point; a disc hit flies to the bar as the mover lands; a disc
  enters from the bar; a disc borne off flies into its side's tray. A view that does not show
  one step (a sleight, two steps at once) flies nothing.
- Nothing waits for a flight: a click goes to the board as before, and a newer view lays the
  board again and plans its flights anew.

### Durak: what beat what

When everything on the table is beaten and nobody may throw in, the bout is **beaten off and
lies on the table** (`OZG_DurakState.Beaten`) for the session's pause, then goes to the
discards. While it lies the status says "Бито" / "Beaten off", nobody is waited for, nothing
may be played (`STR_OZG_DURAK_NO_BEATEN`), and the defence that left nothing to throw in has
landed on the table like any card laid. A bout taken goes at once: its cards were seen as they
were laid.

The pause is the session's (`OZG_Game.TakeHold`, `Holding`, `HoldDone`, a game that holds
nothing by default): every tick it tells the game the setting, and the step is made once the
pause is over. Rules alone (the benches, the fuzz) are told none and close a bout at once, as
before. `Beaten` is kept with the game, so a game saved while its table lay should close the
bout one pause after a restart (by the code; not tried on the stand).

The setting is `DiscardPauseSeconds` of `OZ_Games_Settings.json` (version 13; a file of version
12 gets 3): 3 seconds by default, 0 at once, at most 30. In VPP: "Ігри" -> "Налаштування" ->
"Час", the last row, "дурень: пауза перед відбоєм, с" / "durak: pause before the discards, s",
"0 — без паузи" / "0: no pause" (`OZG_VppPane.c`, the layout made from
`ui/css2layout/ozg_vpp_settings.txt`; the canvas's `GamesSettings.dc.html` has the row too).

### Durak's journal: the bout being played

The window's journal at durak shows the lines after the last bout closed or the deal; a seat
that left with its cards begins it with its own line. The game says "Бито" or "Карти забрано"
as a bout closes (`STR_OZG_DURAK_SAID_SWEPT`, `_SAID_TAKEN`): the journal begins again after
it and does not show it, so right after a bout it is empty. The view still carries the game's
last lines, which the flights read.

## What the stand answered

Captures of the window at about 16 frames a second (so to some 60 ms):

| what | from setting off to the last change |
|---|---|
| draughts: a capture of three, `c3:e5:c7:a5` | 1.10 s, each piece taken fading as the man passes it |
| draughts: a man crowned on the far rank | 0.30 s, the crown as it lands |
| chess: castling (the king and the rook together) | 0.39 s |
| chess: a knight's capture | 0.37 s |
| chess: a pawn promoted | 0.31 s |
| nardy: a step | 0.39 to 0.49 s |
| nardy: a hit (the mover, then the disc hit to the bar) | 0.70 s |
| nardy: entering from the bar | 0.48 s |
| nardy: bearing off into the tray | 0.52 s |
| durak: the defence from the hand to the table | 0.35 s (the flight), 0.43 s of frames |
| durak: the beaten table lying, pause 3 | 3.4 to 3.5 s (begun by a pass; begun by the defence, from its landing) |
| durak: the sweep and the draws | 0.97 to 0.99 s |
| durak: pause 0, the defence and the sweep in one view | 0.97 s, the card never seen on the table (as before) |

The pause runs on the session's one-second tick, so 3 seconds lie 3 to 4. Also checked: a move
during the pause refused; the journal empty after the sweep; the VPP row saved (3 -> 0 through
the confirm bar), read back (0) and put back to 3; the English texts at 3840 x 1600 (the table,
the journal, the status, the VPP row).

## What the stand found

- Two shots of a defence that left nothing to throw in (one in each language) showed the card
  still at its place in the defender's hand and only the attack card on the table. The client's
  script log (`flights rev 19: laid 1` at 21.073, `all landed` at 21.417, the shot's file
  written at 21.927) and a capture of nine seconds showed that both shots were taken inside the
  card's 0.35 s flight: nothing to fix. A shot meant to show the table waits a second after the
  move (`docs/test-commands.md`).
- Seen in passing, not touched: the draughts plate's badge "хід суперника" overlaps "на дошці
  12"; a piece a sleight took off counts among the pieces taken; at nardy the tray's count
  rises before the disc borne off lands.

## Published

On the owner's word ("commit to git and publish in the Workshop"), on the morning of
2026-12-02: this work and the release commit `6a34933` pushed (`f8798a6..6a34933`); OpenZone
Games 0.7 (Workshop 3845773524, 5 files, 24,998,424 bytes, 05:35:17Z) and OpenZone Games for
VPP Admin Tools 0.5 (3845883015, 5 files, 189,276 bytes, 05:35:30Z), both read back as this
upload. They were built from a clean checkout of `6a34933`, not from the working tree, which
holds the body's moves, not yet committed: every one of the games pbo's 491 entries and of the
glue's 6 matched `6a34933` (git blob hashes), that build booted clean on the stand (16 games, no
problems, no errors or warnings) and its client half compiled. The games' page text did not
change; the glue's names the new setting, and its public listing read back equal to
`packaging/OpenZone_Games_VPP.workshop.bbcode`. The change notes, in English and Ukrainian: the
pieces in flight, the king turned over, the darker shape, durak's pause and journal; for the
glue, the new row of TIME.

## Open

- The design canvas's boards (draughts, the stalker set) still draw the king as a disc on a
  disc and the shapes at 36%, and do not fly: to be redrawn when the owner wants them.
- Corners flies by the same code; not looked at on the stand.
- The pieces of a board laid out in the world do not fly (the world's board shows the position;
  the boards and dice design's phase 6 is "not now").
