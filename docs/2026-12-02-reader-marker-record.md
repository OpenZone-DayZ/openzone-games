# A marker for whoever knows a marked card: record

2026-12-02. The owner: "right now the one who has noticed that a card is marked
(but does not know) and the one who knows for certain see it alike. The one who knows has to be
given a more convenient marker, because the one there is is hard to make out; for the one who
just 'noticed' leave it as it is, it is a small test of attention." The design is
`E:\openzone\docs\specs\2026-11-24-openzone-games-cardsharp-design.md` (§0.14, §4.4).

**Not checked on the stand.** The owner asked for the stand to be left alone that day. Nothing
here has been compiled by the game or looked at in it; what was checked without it is below.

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

## What did not change

What a noticer is shown: the same 199 pictures at the same places. The sheet keeps the signs and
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

## To check on the stand

`docs/test-commands.md`, "Marks and studying a card": the compile on the server and the client; a
reader's labels at the far, the left and the right seat and on the stock, classic and stalkers',
1920 x 1080 and 3840 x 1600; the pins in the hand, on the table, on the trump, on a hand laid open;
a table where one player reads some cards and notices the rest; ochko's deck and preferans's talon,
for the reader and for the noticer; a shake and a flight (the label moves and hides with its card).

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

## Seen in passing, left as it is

- A very crowded fan: past thirty-one cards the label, at its least size, goes a little under the
  next card; from sixteen on its rank is under 10 px high at 1080 rows.
