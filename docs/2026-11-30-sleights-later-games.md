# Sleights at the later card games (2026-11-30)

The owner, in English: card sharping belongs to every card game -- he had said so before,
and the build of 2026-11-25 left it to durak alone (`docs/2026-11-25-stakes-and-games-design.md`
§1, a choice nobody asked for and nobody wrote down as his word). Asked which games, he
answered: hold'em and ochko as durak, preferans and bridge the swap alone. Then, seeing the
dealer's frame: a card drawn out of the deck into the pockets must lie there face up, even
when the dealer did not see what he drew.

## The rule

| game | in play | before a deal (the dealer: by the game's rules since the same evening, `2026-11-30-dealer-by-rules.md`) |
|---|---|---|
| durak | slip, swap, throw | deck-in, deck-out, pick |
| hold'em | slip, swap, throw | deck-in, deck-out, pick |
| ochko | slip, swap, throw | deck-in, deck-out, pick |
| preferans | swap | -- |
| bridge | swap | -- |

- **Why the swap alone at preferans and bridge**: a card more or fewer in a hand leaves the
  tricks unplayable (each game's check counts every hand against the tricks left); a card
  for a card keeps the count.
- **Hold'em**: a slip leaves a hand of three, a throw one of one; the best five of whatever
  the hand holds and the board win (`BestScore` takes any number). A card thrown lies in the
  muck, face down, which the window now lays where durak's discards lie ("Скинуті"). Only a
  seat still in the hand may be touched. The dealer's choice comes to his own two at once.
- **Ochko**: a hand in play may be touched -- a player who bet and holds cards, taking them or
  standing; the banker while he takes his own. After a change the rules settle as after a
  card taken: twenty-one or two aces stand, over twenty-one is bust (a player who stood and is
  now over is bust too). A card thrown lies on a heap of its own ("Скинуті"). The dealer's
  choice comes to his seat first, whenever it takes a card.
- **Every other rule of sleights is durak's**: the deal's three, the roll of being seen, the
  shake for whoever saw, the server's log line for the admin, the flights in the doer's window.

## Drawing by chance (the dealer's deck-out with no card named)

Until now the server picked such a card at the deal and the strip showed a back until then.
Now the dealer's click asks the server (`OZG_Const.OP_DECK_DRAW`), which picks a card of the
place at once, keeps it for him and tells him its face: it flies from the deck into the strip
face up. Nothing moves before the deal; the stack names the card by its key, accepted as a
card he reads would be. A deal ends the keeping; no more of them than his sleights of a deal.
The head of his view carries them too (`OZG_WView.Drawn`), so a window shut and opened again
still shows them. The stand's `stack` and a stack's `out=*` still draw at the deal.

## Built

- `OZG_Game.SleightKind(kind)`, `HasSleights()` and `DealerSleights()` from it,
  `SleightKinds()` for the window; durak takes every kind.
- `OZG_CardGame`: the sleight hooks of the four games in one place (in, out, swap, throw,
  the records, the dealer's choice into his hand after a deal), each game saying where its
  hands, its used-up names (`Gone`, on the state: a save from before has none) and its pile
  for a throw lie, whether a seat may be touched and what the rules settle after.
- The session checks each kind (`STR_OZG_SAY_SLEIGHT_NO_KIND`); between deals the dealer's
  frame shows only where the game takes any of his three, and the pick only where it takes
  the pick. **Found and fixed**: the dealer's stack was tried "on paper" without the players'
  stacks, so at a game for chips every seat folded and the deal was refused ("wrong number
  of players") -- it never showed before because no game for chips took a stack.
- The window of the later games: the strip of pockets, the panel (only the kinds the game
  takes, stacked from the first place: preferans and bridge show "Підмінити карту" alone),
  the dealer's frame, clicks on the pockets, the deck and the hand while a sleight is armed,
  the hand lit as durak's, the flights of the doer's sleights, the heap of discards; the box
  for an amount moves right of the strip while it shows.
- **The heap's place**: at durak's place the heap lay over hold'em's fifth card (seen on the
  stand). A later game's heap is now smaller (0.7 of durak's backs) and lies right of the
  row, halfway to the right-hand seat's fan, at the row's height: the band a crowded table
  (more than five other seats) leaves between the plates turned inwards. Its name stands over
  it, and not at a crowded table, where a plate lies there.
- **The panel only while a sleight may touch the seat** (`OZG_Game.SleightOpenTo`): a hand
  folded at hold'em is out of the deal, and its panel went on showing lit buttons the server
  then refused (seen on the stand). The head now gives such a seat no count, so the panel and
  the strip go; at ochko they come while a hand may be touched.
- **The dealer's frame hides the status line**, as durak's does: "Оберіть варіант і
  роздавайте" lay over the row of cards he reads (seen on the stand).

## Measured on the stand (NHChernobyl, instance 84, diag 1.30)

`gfuzz` with `sleights=` (any kind by chance; a kind the game does not take must be refused)
and `picks=1` (the dealer chooses two cards each deal; hold'em must deal them to him):

| game | deals | moves | sleights done (refused) | dealer's picks | defects |
|---|---|---|---|---|---|
| hold'em, 6 | 300 | 3987 | 555 (165) | 600 held | 0 |
| hold'em, 2 | 300 | 1314 | 575 (16) | 600 held | 0 |
| ochko, 5 | 400 | 5263 | 382 (905) | -- | 0 |
| preferans, 3 | 150 | 5416 | 221 swaps (698) | -- | 0 |
| bridge, 4 | 150 | 8854 | 403 swaps (1169) | -- | 0 |
| durak (`fuzz`) | 150 | 21685 | 588 (121) | -- | 0 |

The first hold'em run found its own check counting two cards in every hand: a deal sleights
touched may now hold any number (`OZG_PokerState.Sleighted`).

## Checked in the window (hold'em, the sharp's classic deck, UA, 1920 x 1080)

- **The dealer's frame** between deals: the cards he reads, "Покласти в колоду з кишені"
  and "Витягти з колоди в кишеню"; the strip of pockets beside it.
- **Drawing by chance**: three clicks on the deck with deck-out armed, each a card at once
  in the strip, face up (7♣, 10♥, 8♠); the server's line for each (`drew 7c by chance for
  his deal`); the window shut and opened again showed them from the head. The deal took
  them by their keys: `seat 0 deckout 7c ... seen by bot1,bot3`, `deckout Th ... not
  shown`, `deckout 8s ... not shown`; "Хитрощів у цій роздачі: 3 з 3" and the panel spent.
- **The owner, at the same table**: the next deal with deck-in of J♦ and 8♠ from the pockets
  (`deckin Jd`, `deckin 8s`), his cards shown and hidden.
- **The muck**: a folded hand's cards on the heap "Скинуті" -- over the fifth card of the
  board at durak's place, which moved it (Built, above). At its new place, on the stand: a
  card thrown by the panel ("Скинути у відбій", 4♣: `throw 4c (card 1) ... not shown`)
  flew into it, its name over it; the board of five laid beside it, clear of it.
- **The dealer's frame with cards he reads**: six cards marked by him (A♠ A♥ A♦ K♥ Q♠ 10♣),
  each a tile with its face in the corner and a tick under it; the owner drew K♥ out by name
  and a card by chance (8♣), and the deal took both (`deckout 8c ... not shown`, `deckout Kh
  ... shown; seen by bot2,bot3`). He was content with it.
- The box for a raise right of the strip ("Рейз до (20-1000)").
