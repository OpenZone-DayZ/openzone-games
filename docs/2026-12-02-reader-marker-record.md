# A marker for whoever knows a marked card: record

2026-12-02. The owner: "right now the one who has noticed that a card is marked
(but does not know) and the one who knows for certain see it alike. The one who knows has to be
given a more convenient marker, because the one there is is hard to make out; for the one who
just 'noticed' leave it as it is, it is a small test of attention." The design is
`E:\openzone\docs\specs\2026-11-24-openzone-games-cardsharp-design.md` (§0.14 to §0.16, §4.4,
§4.5).

The owner asked for the stand to be left alone that day, so this was first checked without the
game (below); on the stand it was checked the next day, together with the smudge of the last
sections ("On the stand").

## What a reader saw, and why it looked the same

The server has told the two apart since phase 3: a reader's view carries the card's face
(`OZG_WRead`), a noticer's only the sign (`OZG_WNotice`). The window drew both with the same
fault in the back's pattern; a reader had the face beside it in pencil, some 6 px high on a fan's
card at 1920 x 1080 and faint by design. On a face a reader was shown nothing at all.

## What was built

- **On a back**: the pencil gives way to a label, pale with a gold edge, the rank and the suit in
  the cards' own font and shapes (the dealer's frame has labelled the cards it offers so since
  2026-11-25). It lies in the top left corner of the back, the strip every fan leaves in sight,
  and is drawn smaller where a fan is crowded (`OZG_Cover.FitOf`): in full up to eleven cards, 0.89
  of its size at thirteen. It is drawn in four turns, and the window takes the one that stands
  upright on the screen (`OZG_GameMenu.QuarterOf`), so it reads the same at the far seat, at the
  two side seats and on the stock. The rank is 13 px high on a fan's card at 1080 rows.
- **On a face**: a gold pin, a ring round a dark dot, under the index; on the trump, of which the
  stock leaves only the end in sight, in the other top corner. The server's reads name the cards
  that lie face up for the player too (`OZG_WRead.MakeFace`): the own hand, hands laid open, the
  table, the trump.
- **On top of a pile** in the later games (ochko's deck, preferans's talon), and on the talon's
  open cards: the reader's marker alone.
- **A card both noticed and read** shows the reader's marker and not the speck.
- Stand: `reads` names faces as `f<card>/<sign>`.

## What did not change (that day)

What a noticer is shown: the same 199 pictures at the same places (until the next day, "A
noticer's smudge"). The sheet keeps the signs and
the speck where they lay on it (the pencils' places stay empty), so they come out of the texture's
compression as they did; the label and the pin lie in the rest of the sheet, sixteen pixels and
more away.

## Checked without the game

- The generators run unchanged first: what they make came out byte for byte as committed (the
  `.paa` aside, which was not made in that run).
- Old against new: 199 pictures of signs and the speck the same to the pixel, 396 boxes the same;
  the two `.paa` turned back into pictures, every sign laid over black and over white: no pixel
  differs.
- The window's places worked out apart from it (`PaintFan`, `OZG_Cover`): the label lies clear of
  the next card for 2 to 31 cards in a fan; the pin in the player's hand up to 31 cards, in a hand
  laid open up to 19; clear of the card that beat it, and on the trump's end.
- The labels and pins laid by the same numbers over shots of 2026-11-30 (durak, classic and
  stalkers'; bridge).
- The linter's rules over every script of the mod and of its bridge: nothing.

## The same in every game (the owner, the next day)

This record first left as it was a gap found on the way: in the later games the window had never
drawn a noticer's sign on the top of a pile (ochko's deck, preferans's talon) nor the specks on the
talon's turned-up cards, though the server sent them, and "leave it as it is for the one who
noticed" was read as "do not touch". The owner: the marks must be drawn the same in every game.
"As it is" was the look, not the gap.

Since then one method draws the top card of every pile, durak's stock included
(`OZG_GameMenu.MarkTop`: the reader's label, else the noticer's sign), and every face, the talon's
turned-up cards included, goes through `MarkFace`. Every place the window lays a card was gone
through against durak's: the other seats' fans and hands laid open, the own hand, the table, the
trump and the piles now draw the marks by the same methods in every card game. The discards' heap
and a later game's backs in a row carry none, in any game: the server says nothing of them.

## A noticer's smudge (the owner, 2026-12-03)

Shown the rendered table, the owner: "'noticed' is hardly to be seen on the classic deck, nor on
the stalkers' one. I want the old 'knows - was' to become the new 'noticed', but without the
rank and the suit: just smudges in the same place on every card, about equally bright." Then:
"do not put a tick".

The faults drawn into the back's pattern (five kinds by the mock-up of 2026-11-24) give way to a
pencil smudge in the back's top left corner, where the reader's pencil wrote the face until the
day before (`OZG_MarkPlaces`: one box a sign, the same corner on every back). A sign still picks
the smudge's shape, so two noticed cards tell apart: two marks side by side of ten kinds
(scribble, cross, loop, wave, zigzag, hook, two dashes, spiral, arc, squiggle; no tick), each
turned and moved by the sign's own lot, and every smudge drawn with the same amount of lead.

How plain a mark is was counted as the luminance it changes on the back, summed over its pixels:

| on the back | classic | stalkers' |
|---|---|---|
| the faults of 2026-11-24, median (weakest) | 6 (3) | 17 (2) |
| the reader's old pencil | 37 | 57 |
| the smudge in the old pencil's lead | 35 | 57 |

On the classic deck's dark red the old pencil's lead stays dim, so the pencil is pressed harder
there (`OZG_MarkPlaces.HardOn`: darker ink, more lead), held by eye against the stalkers' at the
owner's 3840 x 1600; a pale pencil changed the classic back as much by the count and was lost in
its cream lattice. The smudge is moved where a fan leaves it in sight (`OZG_Cover.PutSeen`), as
the speck and the label are: whole up to ten cards; at thirteen (bridge) its right part goes a
little under the next card, as the old pencil's did. A reader is shown the label alone, which
lies over that corner; on the dealer's tiles the label hides the smudge whole. The kit window
rings the mark it shows, the smudge now, through the same `SignBox` and `SignImage`.

## On the stand (2026-12-03)

Built from a clean worktree of `b8aaa2f`, so that the uncommitted work of another session in the
tree stayed out: the build that went out. The linter over the mod and its bridge, the compile on
the server and on the client, the stand's verdict (sixteen games, no problems). In English at
1920 x 1080, one table at a time (`docs/test-commands.md`, "Marks and studying a card"), where an
id that sits nowhere marked every card, the player noticed every one and read six:

- durak, the classic deck and the stalkers': the labels upright at the far, the left and the
  right seat, the smudge on every other back and on the stock's top, the pins in the own hand;
- ochko's deck: the smudge on its top, which the window had never drawn before;
- preferans: the smudge on the talon's top, the labels in the two other seats' fans of ten
  cards, the pins in the own hand.

The smudge on the classic deck is seen when looked for, about as plain as the old pencil was. The
owner, shown the table: "in short, it suits me, we push."

Not checked on the stand: the window in Ukrainian (no string changed; the owner saw no sense in
it), bridge's fans of thirteen, 3840 x 1600, a hand laid open, the talon turned up, a shake and a
flight.

## Published

On the owner's word ("we push to the Workshop and to git, your changes and those of the other
agent, who worked on the hologram"), on the morning of 2026-12-03: these marks, the placing of
`adf90cf` with its measurements, the release commit `8be9288` and this record pushed (from
`b901d1c`); OpenZone Games 0.9 (Workshop 3845773524, 5 files, 25,200,704 bytes, 03:40:45Z), read
back as this upload. Built from a clean checkout, not from the working tree, which holds another
session's body moves, not yet committed: the build checked on the stand above, every one of its
pbo's 495 entries the same as in `8be9288` (git blob hashes; the release commit changes only the
version and this record). The page text did not change. The change note, in English and
Ukrainian: a reader's label and pin, a noticer's smudge the same in every card game, laying out
without jerks.

## Seen in passing, left as it is

- A very crowded fan: past thirty-one cards the label, at its least size, goes a little under the
  next card; from sixteen on its rank is under 10 px high at 1080 rows.
