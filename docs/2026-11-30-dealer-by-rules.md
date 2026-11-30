# The dealer by the rules, and a deck with cards alike (2026-11-30)

## The owner's words

Seeing the host deal hand after hand at hold'em, the owner asked (in Russian; here in
English): "why does the same person always deal?" The answer: "Deal" was the host's (the
platform's design of 2026-11-23, §6.1: the host "chooses the game and its variant, deals,
removes players, and folds the game" -- a choice of the design, not his word), and the card
sharp's design (§6.5) made "whoever presses Deal" the dealer, so the host did the dealer's
three every deal. His word then: **"the dealer MUST be the one on whom it falls by the
rules."**

The same evening, on the swap at bridge: "did you account for there being cards alike in a
deal?", and "after all the work, check every card game for whether it breaks when the deck
holds cards alike."

## Who deals

| game | the dealer of the next deal | the first deal |
|---|---|---|
| hold'em | the button: the seat with chips after the one that had it | the host's seat |
| ochko | the banker (the bank stays with him until it is broken or closed) | the host's seat |
| preferans | the seat after the one that dealt | the host's seat |
| bridge | the seat after the one that dealt; the same one after a deal passed out | the host's seat |
| durak | the durak of the game before ("the durak deals") | the host; also after a draw, or when the durak is not dealt in |

The first deal stands where drawing lots would: each game already began its rotation at the
host's seat (`hint host=<seat>`), and still does.

- **One rule for both**: each game names its dealer by the same code its `Begin` uses
  (`ButtonFor`, `BankerFor`, `DealerFor`; durak's `DealerSeat`), so the seat shown "Deal" is
  the seat the deal is dealt by. `OZG_Game.DealerSeat(seats, hint)` (-1 for a game that names
  none: dice and boards, which the host starts as before) and `DealtBy()`.
- **The session** asks it for the seats a deal would take now and the hint it would hand
  (`DealSeats`, `DealHint`, `NextDealer`): only that player may press "Deal"
  (`STR_OZG_SAY_NOT_DEALER` for anybody else), only he is drawn the dealer's frame and may
  draw out of the deck by chance. The head of every view says who it is (`DealerSeat`).
- **The host keeps** the game, the variant, the chips, the seats and folding.
- **A seat out of the deal keeps the hint**: before, a hint was dropped when the seat it
  named was not dealt in, and a hold'em button whose player had no chips went back to the
  host; now the button moves past him. A seat with another player on it still drops the hint
  (the durak's or the banker's role is the player's, not the seat's).
- **The window**: "Роздати" for the dealer only; the status says "Ваша черга роздавати" to
  him (the host who deals and has a variant to choose: "Оберіть варіант і роздавайте"),
  "Роздає <name>" to the others; the log "<name> роздає" for every deal ("deal <seat>
  <name>"; an older log's "deal" still reads "Роздано").
- **The stand**: a bot whose turn it is to deal deals three steps after the deal before
  ended; `who=dealer` on `ask` and `stack`; `redeal` deals by the dealer; `deckreads` says
  the dealer's seat.

## A deck with cards alike

A deck takes whatever cards are put into it: a dealer's "Покласти в колоду" of a card of
another deck, a card from a pocket. Every card of a deal has a name of its own -- a second
A♠ is `As.1` (`OZG_Cards.CopyNamed`) -- so hands, moves and the check that every card of the
deal lies somewhere exactly once tell twins apart; the rules compare faces, and a twin does
not beat its twin (in a trick the one laid first wins). Bridge and preferans deal 52 and 32
of a fuller deck and leave the rest out of the deal.

## Checked (NHChernobyl, diag 1.30)

**By script**, `gfuzz`'s new check (the dealer named before the deal is the seat that dealt
it) and `twins=` on both fuzzers:

| run | deals (games) | moves | sleights done | the deal passed | defects |
|---|---|---|---|---|---|
| hold'em, 6, picks | 300 | 3811 | 505 | 300 times, 6 seats | 0 |
| ochko, 5, picks | 400 | 5304 | 268 | 151 times, 5 seats | 0 |
| preferans, 3 | 150 | 5259 | 232 | 150 times, 3 seats | 0 |
| bridge, 4 | 150 | 8757 | 394 | 145 times, 4 seats | 0 |
| durak, twins=8 | 150 | 35296 | 1189 | -- | 0 |
| hold'em, 6, twins=8 | 300 | 3972 | 532 | 300 times | 0 |
| ochko, 5, twins=8 | 400 | 5490 | 294 | 141 times | 0 |
| preferans, twins=8 | 150 | 5388 | 248 | 150 times | 0 |
| bridge, twins=8 | 150 | 8660 | 361 | 144 times | 0 |
| durak, twins=30 | 100 | 45096 | 1651 | -- | 0 |
| hold'em, 8, twins=30 | 300 | 5017 | 644 | 300 times, 8 seats | 0 |
| ochko, 8, twins=30 | 300 | 5285 | 246 | 135 times, 8 seats | 0 |
| preferans, twins=30 | 150 | 5196 | 227 | 150 times | 0 |
| bridge, twins=30 | 150 | 8762 | 363 | 146 times | 0 |

No script error in the server's log after them.

**In the window** (UA and EN, 1920 x 1080, the host and three bots):

- Hold'em: after the host's button the status read "Роздає Taras" and the host's column had
  no "Роздати"; the bot dealt by itself, the log "Taras роздає", his plate "баттон"; the deal
  went round 2, 4, 6 and came to the host: his frame and "Роздати". EN: "You deal. Before the
  deal:", "Deal", "Survivor deals", the heap's "Discarded".
- Bridge: "Ваша черга роздавати"; in play the panel "Підмінити карту" alone; the next deal the
  bot after the host dealt by itself. A bridge deal held two 5♣ and two J♦ (cards put back
  into the deck from the pockets) and was played to its end (110 to north-south).
- Durak: the host dealt the first game, the durak Bohdan the second ("Роздає Bohdan", "Bohdan
  deals"), attacked by the seat before him; two J♦ in a hand.
- Bridge refused to deal when the deck held fewer than 52 cards (cards drawn out into the
  pockets at hold'em): "У колоді замало карт для цієї гри" -- as it should.

**Found and fixed on the way**: "У вас: пара" of the deal that ended lay over the dealer's
frame (hidden there now, as the status); the string source `strings.csv` lacked the keys of
the shown hand and of the sleights at the later games, which had gone into the generated
`stringtable.csv` alone (put back, the table generated from it byte for byte the same).

**Not changed, seen**: durak's long Ukrainian result ("Партію завершено. Дурень: Bohdan")
reaches the heap of discards at its right; the English one does not.
