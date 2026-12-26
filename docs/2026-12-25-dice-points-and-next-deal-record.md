# The dice's points, one's own plate, the deal's flight and the next deal: record

2026-12-24 and 25. The owner's words (chat, Russian; here in English):

- "In OpenZone Games the points of the dice are counted wrongly: sometimes they are simply
  not counted."
- "In some modes one still cannot click one's own name plate to give oneself cards."
- "In poker the animation of the deal does not work as it should."
- And, the same day: "for some reason after every deal in poker a new game is offered,
  instead of going on with the poker."

Nothing is given by a click on a plate but chips, and on 2026-12-01 his word was that the host
could not give himself any: "cards" is read as chips here.

The stand: NHChernobyl, diag 1.30.164484 (`E:\dayzmod\testserver\games-nh`), the client in the
"Russian" slot (the Ukrainian texts) and in English, 1920 x 1080 and 3840 x 1600.

## 1. The dice's points

Two causes, found apart.

### 1.1 No view of a dice game ever reached its players

`OZG_Session.Push` sent every seat its view so:

```
SendTo(OZG_Sessions.PlayerOf(s.Uid), OZG_Const.OP_VIEW, ViewBody(v, s.Uid));
```

A dice game's view looks the player up too (`DiceSwapHead` since 2026-11-26, `DicePickHead`
since 2026-11-27), and Enforce hands `SendTo` the value of the LATER call of `PlayerOf`: null.
Every push of all five dice games was lost, to watchers as well. The windows lived on what
they ask for by themselves, once a second, when the place's pulse moves: a throw, a set and
the points between two such questions were never shown.

`PushTo(v, uid)` looks the player up, makes his view and sends it, each a statement of its
own. Two more of the same kind went with it:

- `Pulse` gave the place `CountOf(taken)` and `Busy()`, which counts too: the action's
  "Sit down to the game (2/8)" told how many seats were FREE.
- One head serves every player of a push, and its dice parts were filled for one player and
  not emptied for the next: the cans, the dice in the pockets and the loads he knew. Nobody
  saw it while nothing arrived. `DiceHeadClear` empties them first.

The rule, measured on the stand: a value that a function returned, waiting in an expression,
is lost when something evaluated after it calls the SAME function inside ANOTHER function.
Direct repeats (`F(A(1), A(2))`) are safe. An int, a string, an object (it arrives null), an
array's element, and `A(x) - B(y)` as much as an argument list.

### 1.2 "Thousand": the pits

A turn that ENDED in 200-300 or 600-700 was thrown away, while the log said its points were
written. In the game as it is published
(<https://github.com/sylozap/1000-costi/blob/main/docs/rules.md>) such a turn is written down
and the total FALLS into the pit; lost is the turn that does not climb OUT of it. Three
players, 1500 games: the old rule threw away 49.7-53.4% of the turns written down, the
published one 29.4-32.2%.

- `ThWriteKind` says what writing the points down does now -- kept, not yet (the entry),
  lost in a pit, lost on the barrel -- to the rules, the button, the hint and the bot alike.
- **Every point is said with its number**: a throw, a set put aside ("+15, 15 this turn"), a
  turn written ("210 in all"), a bolt with what it lost, a pit entered and how much climbs out
  of it, the barrel, the overtaken, three bolts. Until now a loss was silent.
- The button that loses the turn says so ("Pass: 10 lost").

The points of a throw were right all along: `ThPoints` against an independent count, every
throw of one to five dice (9330): no difference. Pig, high roll, dice poker and perudo were
read through and count as designed. Unchanged by choice: three bolts take 100 before the
entry too, and the overtaken loses 50 whatever his total (the design's rules; the published
ones differ between themselves here).

## 2. One's own plate

In the card window the own plate was no button at all; in the dice window the click was taken
and nothing showed it. Now the host between two deals of a game for stakes clicks his own
plate as he does another's: a ring round it, "Chips for Survivor (you)", the amount, "Give
chips". Nobody is removed by it. The generator (`tools/make_layouts.py`) makes the plate a
button with its ring; in the dice window the picked plate has a light ring at every seat.

## 3. The deal's flight

Cards flew at durak only. Hold'em, ochko, preferans and bridge played the shuffle and the
deal's sounds, and the cards were there. `OZG_GenFlightPlan` plans for all four: the deal one
card at a time round the table from the deck, hold'em's flop, turn and river, ochko's draws, a
trick's cards from the hands.

A quick move -- a bot's first -- laid every card of the deal down at once, durak's too. A
newer view of the same deal lands now only the cards whose place it changed; the others fly
on. "You have: a pair" and the grid of bids wait for the cards they are about.

## 4. The next deal

Between two deals the table stood as it stands before the first: the game and its variant to
choose, nothing dealt until the next dealer pressed "Deal", and at dice a dialog "The game is
over / New game" over the table.

| goes on by itself | ends with the deal, as before |
|---|---|
| hold'em, dice poker (the owner's "poker"), ochko, high roll, bridge, preferans until the pool is closed | durak, the boards, thousand, pig, perudo |

- **`NextDealSeconds`** (settings version 14; 10 by default, 0 to 120, 0: the button alone, as
  before; in VPP: Games, settings, time). The count runs in the window of the one who deals
  next ("Deal (6)", "Next game (6)"): it deals with the sleights he planned. If his window is
  shut, the server deals two seconds later.
- **The others** see who deals next. The count is told to the dealer alone: one that starts
  again would tell the table he is busy with the deck.
- **The host's "Pause"** stops the game between two deals and gives back the choice of the game
  and of its variant; "Go on with the game" lets it go on. The stop is saved with the place.
- **It waits a minute** for a player who is busy: the dealer's hands on the deck, the host's on
  the chips or the list of games, a player choosing his can and dice; for the host's answer to
  a request (a seat, chips); for a newcomer who took "Sit down to the game" and walks to a
  mark. "Deal" deals at once whatever it waits for.
- **It does not go on** with too few players who are here and have chips: the window says
  which.

## 5. Found on the way

- The host's column at a game for stakes had nine rows where the classic window holds eight
  ("Fold the game" hung under the edge); a request for chips in mid-deal, three more. The
  column goes up and the log gives its lines; the sleights' panel gives way to a request.
- The result of preferans and bridge lay over the names under the last trick.
- The list of games stayed open over a game that had begun.
- After standing up a second notice came, "You are not seated at this game": the window's own
  late question. It is silent now.

## 6. Checked

On the stand, 2026-12-24 and 25, the last of it on the build of this commit:

| what | how | result |
|---|---|---|
| thousand's rules | `gfuzz`, 40 deals of 3 and 40 of 5, seats dropped and absent | 0 defects |
| a push is one player's own | every view pushed against one made anew for that player alone, three players at a table | the same 53 times of 53, and each reached its window |
| the next deal | bots alone: hold'em, ochko, dice poker, high roll, bridge, preferans | dealt 12 s after the end; pig, durak, chess are not |
| the pause and the wait | thirteen checks (who may, what is refused, what is said) | 13 of 13 |
| a newcomer | "Sit down" in the pause, the mark, the host's answer | waits for all three; he is in the next deal |
| a restart | a stopped table | comes back stopped, goes on when let |
| the setting | VPP: 0 saved, 17 s with no deal; 10 again | dealt within 13 s, no restart |
| the windows, UA | hold'em, ochko, preferans, bridge, durak, the five dice games, chess; a watcher; the stalkers' look at hold'em | as above |
| the windows, EN | hold'em, dice poker, high roll, thousand, bridge | as above |

Server and client verdicts: no error, no warning.

Not tried: a table of several living players; the retail server.

**To try it by hand** (chat of the stand): `!ozg can`, lay the can out, `!ozg bots`, "Game:
Thousand" or "Dice poker"; `!ozg deck`, lay the deck out, `!ozg bots 3`, "Texas hold'em", a click
on your own plate, an amount, "Give chips", the same for the bots, "Deal" -- and nothing more to
press for the next one.

## Published

GitHub with this commit; the Workshop on 2026-12-26 as 1.0, together with the hands
(`2026-12-26-hands-record.md`).
