# Trying OpenZone Games on the stand

One person can see a whole game: the stand's mod (`OpenZone_Games_Bridge`, server only,
never published) makes characters that play by themselves and takes a few chat commands.
A real server has neither.

## Joining the stand

The stand is world 83 on port 2302, the diag build, with CF, the core and this
repository's four mods. Through the MCP it is `server_start` and `client_start`. On the
series' own machine two launchers in this repository's root, kept out of git, run the
same two lines by hand: `stand-server.local.cmd` (only when no server is up) and
`stand-client.local.cmd` (`ua` or `en` after it sets the client's language first; the
engine's "Russian" slot carries the Ukrainian texts).

### The stand on the NHChernobyl terrain

Since 2026-11-24 the stand has a second world, on the terrain of "STALKER NewHorizon
ChernobylZone" (Workshop 2727569951; its world is `NHChernobyl`). The terrain's `.wrp`
names models of the game and of "STALKER NewHorizon Objects (Legacy)" (2673371735) only,
so those two Workshop items are all the map needs.

- **The world**: mission `ozgames.NHChernobyl` in the stand's `mpmissions` (the map mod's
  own `MapFiles\mission.NHChernobyl`, with `db\economy.xml` switched to spawn nothing: no
  loot, no infected, no animals, no vehicles), instance 84, the clock at 10:00 on every
  start and running at a watch's pace.
- **A stand root of its own**, `testserver\games-nh`, with its own server profile. The mod
  deletes a session file whose place is not in the world, so two worlds sharing one
  `-profiles` directory would each throw away the other's games.
- **The mods**: this repository's four, the terrain and its objects, CF, the core, VPP
  Admin Tools with the core's window in it, and the MCP bridge.
- **Switching**: the machine half of the MCP profile has two variants beside it,
  `dayz-mcp.local.chernarus.toml` and `dayz-mcp.local.nh.toml`; copy the wanted one over
  `dayz-mcp.local.toml` and call `project_open` again. By hand: `stand-server-nh.local.cmd`
  and `stand-client-nh.local.cmd [ua|en]`.
- **Home on the diag client is the game's own key**: it toggles the free camera, and
  leaving the free camera moves the character to where the camera was (`Insert` moves it
  to the point under the crosshair). With VPP loaded the same press opens VPP's panel too.
- **Places with furniture** (from the terrain's own names): Rostok with the bar at
  5979 5878, Yanov 5297 15715, Skadovsk 2974 19089, the village of the Cordon 5197 902.
  A fresh character appears in the south of the map.

## The chat commands

Typed in the game's chat. The server is told only the sender's name, so a command runs
when exactly one connected player bears it.

| Command | Does |
|---|---|
| `!ozg deck` | a deck of cards (classic) into your hands, or your inventory when they are full |
| `!ozg deck stalker` | the stalkers' deck: stalkers on the aces and kings, mutants on the queens, jacks and tens, and two jokers (54 cards) |
| `!ozg deck sharp` | a card sharp's deck (classic): the same fifty-two cards and ten empty slots more |
| `!ozg deck stalkersharp` | a card sharp's deck in the stalkers' look: the 54 and ten empty slots (64) |
| `!ozg board` | the "3 in 1" board with its 32 chess pieces, 30 discs and two dice, into your hands (in the first seconds after joining the hands take nothing yet, and it lands at your feet) |
| `!ozg can` | the can of dice with its five dice |
| `!ozg die` | one die, to carry for a swap |
| `!ozg kit` | the card sharp's kit (three uses) |
| `!ozg table` | a kitchen table two metres in front of you |
| `!ozg bots` | two bots sit down at the nearest laid-out game (within 30 m) and start playing |
| `!ozg bots 4` | four of them (as many as there are free seats) |
| `!ozg pause` | the bots wait, or play again |
| `!ozg clear` | every bot stands up and goes; the tables made by `!ozg table` are removed. A bot whose game is folded goes by itself within three seconds |
| `!ozg noon` | the clock set to noon |
| `!ozg day` | noon, and daylight kept until the server stops (the stand's clock runs twelve times faster than a watch); again to let the night come |
| `!ozg feed` | your character fed, watered and whole (a stand's character starves while you look at a window) |

A bot moves once every two and a half seconds, so a person can follow the game. It beats
with its cheapest card, opens with its cheapest card, throws in cheap cards only and never
a trump, and now and then takes instead of spending a dear trump.

## A game from nothing

1. `!ozg deck`. The deck is in your hands.
2. Find a table, or `!ozg table`. Any immovable flat thing will do, the ground too.
3. With the deck in hands take "Choose placement" (the item's own action). The mat's
   hologram follows your aim. The panel at the bottom says how many seats the spot has
   and of what kind ("Seats: 8 — standing, guessed"), or why the spot is refused. The
   seats are counted once the hologram stands still, about half a second after it
   stops; while it moves the panel says "Seats: ..." (since 2026-12-03).
   **J** steps through the seat modes: guessed, standing, sitting, on the floor.
   "Standing" and "sitting" put the seats on the floor below the thing the mat lies on,
   "on the floor" on the level of the mat itself. The key is in Settings, Controls, under
   OpenZone.
4. Hold "Lay out the game" for about five seconds. The mat with the deck lies on the
   table, you are the host and, when a seat is within a metre, you are seated and the
   window opens.
5. `!ozg bots`. Two bots sit down.
6. In the window: "Variant" (podkidnoy or perevodnoy), then "Deal".
7. Play. A card that can be played now is lit; a click plays it. When a click could mean
   more than one move (beat one of two cards, or beat and move the attack on) the card is
   picked up first: click the card on the table it beats, or "Move on".
8. Esc closes the window; the seat stays yours. Look at the mat and take "To the game" to
   come back -- or press **J**: seated near your game, the panel at the bottom says
   "[J] — open the game window · [U] — stand up from the game". **U** stands you up without
   the window (2026-12-01): at once outside a deal; in a card deal the window opens on the
   question what becomes of your cards; at a board or dice game in play its window opens.

## The deck is a box of cards

Since 2026-11-24 a deck holds its cards as items, in slots: fifty-two on an ordinary
deck, sixty-two on a card sharp's. **A deck from before that day is empty** (it never
fills itself again): take a new one with `!ozg deck`.

1. With the deck in your hands open the inventory: its slots are under it, eight to a
   row, an empty one as a round ghost. Drag a card out into your pockets; drag it back
   onto an empty slot. (Dropped on the deck's own picture a card is not put in: the game
   swaps your hands. All cards show the same picture for now, a card's own is not drawn
   yet: the cursor over a slot names the card.)
2. Lay the deck out short of that card and deal: the game deals what there is and says
   nothing. With too few cards for the players at the table the deal is refused: "not
   enough cards in the deck".
3. "Fold the game" (the host, from the window) or "Gather the deck" on the mat: the
   very deck lies on the mat's spot with the cards it had, for whoever picks it up
   (since 2026-12-01; before, it came into the folder's hands). There is no count in
   the window: a deck is counted by its slots, in the hands of whoever holds it.
4. More cards than slots: put the cards of a second deck into a card sharp's deck
   until it is full (sixty-two). What a game holds beyond its deck's slots (the
   script's `stuff` puts cards there; the sleights of a later phase will) stays on the
   ground where the mat lay when the game is gathered, as many cards as found no slot,
   picked by chance among all of them.
5. A card of another deck's look keeps its back: in the window it is drawn in its own
   art, and a seat's strip says how many strange backs its hand holds (`6 (1*)`).

## What else there is to see

| To see | Do |
|---|---|
| the seats' marks, and both steps of sitting | stand up ("Stand up" in the window, between games), look at the mat, take "Sit down to the game": the free seats are marked for 20 s. Stand on a mark and take the action again ("Sit here") |
| a seat left with cards | in mid-game take "Stand up", then "Stand up: leave the seat with the cards". The seat's mark is amber; sitting on it gives you its cards back |
| discarding in mid-game | "Stand up: discard my cards": your hand and the table go to the discards and the game goes on without you |
| the host's tools | click a seat on the strip at the top: "Remove the player" (discard his cards, or leave the seat with them), "Discard the cards left here" |
| watching | with no seat at the game take "Watch" on the mat: the same window without a hand and without buttons. It closes when you walk more than five metres away |
| the fan of cards | while a game runs every present seated player whose hands are empty holds a fan, as many cards as he has (eight at most). It goes when the hands are needed for something else |
| a restart | stop the server in mid-bout and start it: the place, the seats, the hands and whose move it is are as they were |
| gathering the deck | "Gather the deck" on a mat where no seat is taken, kept or left with cards; the host folds at any time from the window. The deck that was laid out comes back onto the spot where the mat lay, exactly there |

## Marks and studying a card

The card sharp's kit (until 2026-11-25 a pen) marks a card through the game's crafting,
three cards to a kit (`MarkUses`), and an empty kit is gone: the kit in your hands, a card you
carry dragged onto it, then hold the left button (8 s, `MarkSeconds2`; the gesture takes
about 2 s more). A card in a deck cannot be dragged: take it out first. A card in your
hands is studied closely by its own action, "Study closely" (5 s, `StudySeconds`): you
are told alone "The card is marked" or "Nothing found", and you read a marked card from
then on. (The loupe did this until 2026-11-25; it is gone.)

    oz_games {"op":"give","what":"OZG_MarkTool"}        the kit, into the hands
    oz_games {"op":"give","what":"OZG_Card_As"}         a card, into the hands (the inventory when they are full)

Without the gesture, the server's half of it:

    oz_games {"op":"craft","what":"mark","face":"As"}   the thing in the hands on the ace of spades you carry
    oz_games {"op":"craft","what":"study","face":"As"}  the end of "Study closely" on the ace of spades you carry
    oz_games {"op":"markof","in":"me","face":"all"}     every marked card you carry: sign, by you, read and noticed by you

At the table, with the window open, you are shown what you read at a glance (2026-12-02;
until then a faint pencil, not to be made out). Every back you read in another seat's fan
and on top of the stock (of ochko's deck and of preferans's talon too) carries a pale label
with the face, upright for you at every seat, smaller in a crowded fan. Every
face you read -- in your hand, in a hand laid open, on the table, the trump -- carries a gold
pin under its index (the trump, half under the stock, in its other top corner):

    oz_games {"op":"mark","id":"<id>","face":"all"}     every card of a laid-out game marked by you
    oz_games {"op":"reads","id":"<id>","seat":"0"}      what seat 0's player reads now: <seat>:<face>/<sign> on a back (-1 the stock's top), f<card>/<sign> on a face

Who knows and who only noticed, side by side: one table where you notice every card and
read some of them. The labels and the pins lie on those you read alone; the rest show what
a noticer is shown, the pencil smudge on the back and the speck on the face (next section):

    oz_games {"op":"mark","id":"<id>","face":"all","who":"marker1"}    every card marked by an id that sits nowhere
    oz_games {"op":"noticer","id":"<id>","face":"all"}                  you notice every one
    oz_games {"op":"mark","id":"<id>","face":"As"}                      and read this one: again for Ah, Kd, Qc, Ts, 9h, 6d
    oz_games {"op":"ask","id":"<id>","ask":"deal"}                      a deal takes the marks into the game
    oz_games {"op":"reads","id":"<id>","seat":"0"}
    oz_games {"op":"notices","id":"<id>","seat":"0"}                    none of those seven

`Cheating` 0 in `OZ_Games_Settings.json` switches all of it off: nothing is marked,
studied or drawn.

## A card, a die and a deck handled in the hands (2026-12-26)

Record: `2026-12-26-hands-record.md`.

| In the hands | What to do |
|---|---|
| a card | a click: "Twirl the card" (a click again ends it): it turns flat over the palm, the little finger pushes it on; the button held: "Study closely", five seconds (`Cheating` 1): held by its lower right corner, its face looked over, then its back |
| a die | the button held: "Study closely" |
| a deck of cards, not laid out | the wheel from "Choose placement" to "Shuffle the deck", a click; a click again ends it |

The twirl and the shuffle go standing, crouched and walking, not lying down; the study lying
down too. To have the thing in the hands at once, whatever is in them (it is deleted):

    oz_games {"op":"hold","who":"me","what":"OZG_Card_Qh"}            or OZG_Die_Red, OZG_Deck_Classic, OZG_Deck_Stalker

**As the others see it**: a character of nobody's with the thing in the hands, and the action done
as him. Each doll wants a type of its own, or the first of that type is taken:

    oz_games {"op":"doll","at":"<x y z>","what":"OZG_Deck_Classic","yaw":"80","type":"SurvivorM_Denis"}
    world_action(action_class="OZG_ActionShuffle", subject="SurvivorM_Denis", pos="<x y z>", radius=2)
    oz_games {"op":"doll","at":"<x y z>","what":"OZG_Card_As","yaw":"100","type":"SurvivorF_Linda"}
    world_action(action_class="OZG_ActionTwirl", subject="SurvivorF_Linda", pos="<x y z>", radius=2)

Neither action has an end of its own, so after twenty seconds `world_action` says "failed": that
is the bridge's watchdog. The doll plays on until the server stops; dolls are not saved.

## Noticing

A player dealt deal after deal with marked cards he does not read begins to notice them
(card sharp's design §5): one deal of nothing (`NoticeGrace`; five until 2026-12-01), then a chance of four
percent more a deal (`NoticeStep`) up to forty (`NoticeMax`); a success is one card,
picked at random among the deal's marked cards he neither reads nor notices. Nothing is
said to him. From then on, at the table, its back shows him a pencil smudge in its top
left corner (2026-12-03; until then a fault in the back's pattern, hard to see): the same
place on every card, as plain on every one, no face in it, its shape the card's own, so two
marked cards tell apart; on the classic deck's dark red the pencil is pressed harder. Its
face -- in his hand, on the table, as the trump -- shows a small dark speck just inside the
edge, where that sign puts it. The same in
every card game: on the backs of a fan and on the top of a pile (durak's stock, ochko's
deck, preferans's talon), on every face that lies up (a hand laid open, the talon turned
up). What he noticed stays on the card; the count of deals starts again with every
restart and every game laid out anew.

To see it at once, on the stand only (the server's memory; a restart reads the file
again):

    oz_games {"op":"noticecfg","grace":"0","step":"100","max":"100"}   every deal makes each player notice one more card
    oz_games {"op":"noticecfg"}                                        the three as they stand

With a game laid out (`<id>`) whose cards somebody who is not at the table marked:

    oz_games {"op":"mark","id":"<id>","face":"all","who":"marker1"}    every card marked by an id that sits nowhere
    oz_games {"op":"ask","id":"<id>","ask":"deal"}                      a deal: you notice one card
    oz_games {"op":"notices","id":"<id>","seat":"0"}                    what seat 0's player is shown: b<seat>:<look>/<sign> on a back, f<card>/<sign> on a face
    oz_games {"op":"markof","id":"<id>","face":"all","who":"me","only":"notices"}   the cards you notice, counted
    oz_games {"op":"whole","id":"<id>"}                                 where every card lies: the hands, the table, the stock in order
    oz_games {"op":"redeal","id":"<id>","n":"40"}                      forty deals at once, the noticing tallied against its chance

`mark ... "who":"<a bot's id>"` (the ids are in `seats`) makes that bot a reader of the
cards, and a reader never notices: a table where you alone notice. `noticer` makes an id
a noticer by hand, as a won roll would.

## Sounds and flights

Every change of a game is heard by every client near the place, whether its window
is open or not: the deck put down when a game is laid out and gathered up when it is
folded, the shuffle, the deal's quick run and the trump turned up, a card laid on the
table and a card laid over it, the table taken or swept to the discards, cards drawn
from the stock. These sounds are the mod's own, made from numbers by
`tools/make_sounds.py`. With the core's debug switch on, a client's script log names
every sound it plays (`dbg: sound lay on place <id>: started=1`).

In the window the cards fly: from the stock into every hand at a deal, while the deal
is heard, the trump turned up last; from a hand onto the table; from the table to the
discards or into the taker's hand; from the stock into the hands after a bout. The
log says what flew (`dbg: flights rev 12: laid 1, swept 4, drawn 3`).

    oz_games {"op":"sound","id":"<id>"}                              the place's sound number: its count, what it carries now, its last lot
    oz_games {"op":"sound","id":"<id>","play":"shuffle,deal,trump"}  a lot put on the place, as a deal puts it
    oz_games {"op":"sound","in":"me"}                                the number of the deck in your hands (gathered up)
    oz_games {"op":"shake","id":"<id>","region":"seat1","sound":"lay"}   what a player who saw a sleight will be sent: the sound for him alone, seat 1's fan shaken
    oz_games {"op":"heard"}                                          the bench: what its game made heard since the last ask
    oz_games {"op":"said"}                                           the bench: what its game said for the log (the last move's words, the lines beside)

The regions of a shake are `seat<n>`, `discards` and `stock`.

## Sleights (the card sharp's phase 4)

With `Cheating` 1 a player dealt into the deal in play sees, under the log, the panel
"Sleight of hand" and, on the table, the strip "In your pockets" (the cards he carries
outside any deck). Three sleights a deal (`SleightsPerDeal`):

1. **Slip in from a pocket**: the button, then a card of the strip: it flies into the hand.
2. **Swap a card**: the button, a card of the strip (it gets a ring), then a card of the
   hand: they change places.
3. **Throw to the discards**: the button (it reads "Done" now), then one or two cards of the
   hand; "Done" ends it. One sleight however many cards.

Before a deal the host on his seat (the dealer) sees his frame on the table instead: "Put
into the deck from a pocket" (then a card of the strip), "Draw out of the deck into a
pocket" (then the deck for a card by chance, or a card of the row he reads), and a tick
under each card he reads to deal it to himself (`DealerPicks`, 2). Each act is one
sleight; the ticks together are one. "Deal" does them all.

Every sleight rolls (`Caught<kind>`): if it shows, every other seated player present rolls
`SpotPercent`; who saw it is shaken that part of the table with the sound, and nobody's log
says anything. The server's log has a line for every sleight with the player's id
(`sleight: <id> seat <n> <kind> <what>, place <id>, deal <n>: <the rolls>`).

The stand's ops (the place's id `id=`, a player `who=me|<id>`; a puppet holds cards in jeans):

    oz_games {"op":"sleightcfg","all":"100","spot":"100"}               every sleight shows and everybody sees it (all=0: nobody)
    oz_games {"op":"sleightcfg","per":"10"}                             ten a deal (the file is not written: a restart reads it again)
    oz_games {"op":"give","what":"OZG_Card_Qh","style":"stalker"}       a card of a look into the pockets (hands=1: into the hands)
    oz_games {"op":"pockets"}                                           what you carry: face/look/sign and where
    oz_games {"op":"sleight","kind":"slip","face":"Th"}                 slip the ten of hearts you carry into your hand
    oz_games {"op":"sleight","kind":"swap","face":"Ks","card":"Tc"}     your king of spades for the ten of clubs of your hand
    oz_games {"op":"sleight","kind":"throw","card":"Ad"}                a card of your hand to the discards
    oz_games {"op":"sleight","kind":"throw","card":"Ac","more":"1"}     its second card
    oz_games {"op":"sleight","who":"bot1","kind":"throw","card":"Jh","after":"1500"}   a puppet's, in 1.5 s
    oz_games {"op":"stack","in":"6c","out":"1","picks":"As Ah"}          deal with the dealer's three
    oz_games {"op":"deckreads"}                                         what the dealer may choose or draw by name
    oz_games {"op":"sleights"}                                          the deal's number and everybody's count
    oz_games {"op":"ask","ask":"act","move":"a:6c","after":"2500"}      a move in 2.5 s (for a shot of a card in the air)

A dealer only ever chooses cards he reads (marked by him or studied closely), never one he
only noticed.

## The later games and their stakes

Ochko, Texas hold'em, preferans and bridge are laid out like durak (a deck, "Choose
placement", "Lay out the game"). In the window the host's column has "Game: <name>":
between deals each press steps to the next game the server offers (the settings'
`GameIds`, in the order durak, ochko, hold'em, preferans, bridge). Preferans needs three
seated players and bridge four; ochko and hold'em two to eight.

**Chips** (ochko and hold'em). A seated player's column says "Your chips: N (brought in M)".

- The host gives chips between deals: a click on a seated player's plate shows "Chips for
  <name>", a box for the amount and "Give chips" (the host gives himself chips the same
  way, from his own plate).
- Somebody who takes "Sit here" at a game for stakes is not seated: he is told "You asked
  the host to let you in", and the host's column shows "<name> asks to sit" with the box,
  "Let in" and "Refuse". Letting in with 0 gives back the stack a returning player left
  with.
- A seated player who is not the host has "Ask for chips"; the host sees "<name> asks for
  chips" and gives or refuses as above.
- A deal takes only the seats that have chips.
- Folding the game or gathering the deck leaves a paper (the mod's own, since 2026-11-30)
  in a pocket of whoever did it, else on the spot where the deck lay: the game, the world's
  date, and a line a player -- brought in, at the end, the difference. Its "Read" holds it
  up to the face and shows it in a window of its own.

**Bots**: `!ozg bots 3` at a game for stakes seats three bots with 1000 chips each; they play
the later games by each game's own simplest sensible move.

The same through the MCP bridge (`<place>` is the id `places` names):

    oz_games {"op":"ask","id":"<place>","who":"me","ask":"game","val":"poker"}
    oz_games {"op":"ask","id":"<place>","who":"me","ask":"chips","seat":"0","val":"1000"}
    oz_games {"op":"bots","id":"<place>","n":"3","on":"0"}       three bots, waiting
    oz_games {"op":"bots","id":"<place>","n":"0","on":"1"}       the bots play
    oz_games {"op":"ask","id":"<place>","who":"me","ask":"deal"}

`val` of `game` is a game's id: `durak`, `ochko`, `poker`, `preferans`, `bridge`. The
host answers a request with `ask=let` (`how` the asker's id, `val` the amount) or
`ask=refuse` (`how` the asker's id); a seated player asks for chips with `ask=rebuy`.

**The book of chips, with no player at all**: a place laid by script, a puppet for its
host, two bots; a deal played out, then chips given to a seat of that deal. The next deal
must deal that seat its last stack and the chips given (until 2026-11-25 the chips given
between deals were taken back at the next change); the fold leaves a paper whose two
columns add up to the same sum (the server log has it: `place <id> paper: ...`).

    oz_games {"op":"lay","at":"<x y z>"}                              a place by script (flat ground, two metres from any other); its id
    oz_games {"op":"puppet","id":"<place>","seat":"0","name":"Hosta"}  a character on seat 0, the host; its id (puppet1 on a fresh server)
    oz_games {"op":"ask","id":"<place>","who":"puppet1","ask":"game","val":"poker"}
    oz_games {"op":"ask","id":"<place>","who":"puppet1","ask":"chips","seat":"0","val":"1000"}
    oz_games {"op":"bots","id":"<place>","n":"2","on":"0"}
    oz_games {"op":"ask","id":"<place>","who":"puppet1","ask":"deal"}
    oz_games {"op":"auto","id":"<place>"}                             the deal played to its end; the stacks
    oz_games {"op":"ask","id":"<place>","who":"puppet1","ask":"chips","seat":"2","val":"500"}
    oz_games {"op":"ask","id":"<place>","who":"puppet1","ask":"deal"}  seat 2: its stack and 500
    oz_games {"op":"ask","id":"<place>","who":"puppet1","ask":"fold"}  the paper

**The rules alone, by script**: `gfuzz` plays one game deal after deal with no world at
all (the bots' moves and, forty times in a hundred, a move by chance) and checks after
every move that every card is somewhere exactly once, that no chip is made or lost, that
both halves of the view read, and every seventh move that a save loads back; it answers
the moves, the longest deal, the rebuys it gave and the defects (0 expected). `phands`,
`bscores` and `pscores` play hands and deals whose answer is known (hold'em's ranks,
bridge's scores, preferans' pools and a closed pool's balance):

    oz_games {"op":"gfuzz","game":"poker","deals":"300","players":"8","chips":"1000","seed":"1","opt":"blinds=5-10"}
    oz_games {"op":"gfuzz","game":"ochko","deals":"150","players":"4","drop":"40","away":"60"}    players stand up (drop) and walk away (away), per mille of moves
    oz_games {"op":"gfuzz","game":"preferans","deals":"1000","players":"3","opt":"pool=10"}
    oz_games {"op":"phands"}    {"op":"bscores"}    {"op":"pscores"}

The numbers of 2026-11-25 are in `2026-11-25-stakes-and-games-record.md`.

## Showing a hand (2026-11-30)

At any card game a player dealt in sees, under the move buttons right of his hand, "Show
my cards" ("Відкрити карти"): the first click arms it ("Yes, show them"), the second sends
it, any other click takes the arming back. His hand then lies face up for everybody who
sees the table, his plate says "cards shown", the log "<name>: shows their cards"; "Hide
my cards" closes it with one click. No button where nothing lies face down: no cards, or a
hand the rules lay open (ochko's banker and a settled seat, the hold'em showdown, the bridge
dummy, an open whist). A new deal starts with every hand closed. A bot shows or hides only
when told:

    oz_games {"op":"ask","id":"<place>","who":"bot4","ask":"show"}
    oz_games {"op":"ask","id":"<place>","who":"bot4","ask":"hide"}

The rules check it by script: `show=<per mille of moves>` on `fuzz` (durak) and `gfuzz`
opens and closes hands by chance (now and then it asks for the wrong one, which must be
refused) and checks after every change that a hand laid open shows no back, one that may be
opened no face; a save loads back with it, and a few more are tried after a deal's end.

    oz_games {"op":"fuzz","game":"durak","games":"200","seed":"1","show":"120","drop":"5","sleights":"20"}
    oz_games {"op":"gfuzz","game":"bridge","deals":"150","players":"4","seed":"1","show":"150"}

## Sleights at the later card games (2026-11-30)

Hold'em and ochko take every sleight and the dealer's three, preferans and bridge the swap
alone (`2026-11-30-sleights-later-games.md`). The window is durak's: the pockets, the panel
"Спритність рук" (preferans and bridge: "Підмінити карту" alone), the dealer's frame before
the dealer's deal; a thrown card lies on the heap "Скинуті" (hold'em's muck). "Витягти з колоди
в кишеню" and a click on the deck draws a card by chance at once: it lies in the pockets face
up until the deal takes it there. By script:

    oz_games {"op":"ask","id":"<place>","who":"me","ask":"deckdraw"}     a card drawn by chance for the dealer
    oz_games {"op":"deckreads","id":"<place>","who":"me"}                 the head: drawn cards with their keys, the kinds, the dealer's seat
    oz_games {"op":"gfuzz","game":"poker","deals":"300","players":"6","sleights":"150","picks":"1","opt":"blinds=5-10"}
    oz_games {"op":"gfuzz","game":"bridge","deals":"150","players":"4","sleights":"150"}

## Who deals (2026-11-30)

The dealer by the game's rules deals, not the host (`2026-11-30-dealer-by-rules.md`):
hold'em's button, ochko's banker, the next seat round preferans and bridge (the same one
again after a bridge deal passed out), durak's durak of the game before; the first deal of
a game, the host. Only the dealer sees "Роздати" and the dealer's frame; the others read
"Роздає <name>" where the status stands, and the log says "<name> роздає". A bot whose turn
it is to deal deals by itself (bots on), three steps after the last deal ended.

    oz_games {"op":"deckreads","id":"<place>","who":"me"}               "dealer seat <n>": who deals next (-1 while a deal is played)
    oz_games {"op":"ask","id":"<place>","who":"dealer","ask":"deal"}     the deal, by whoever deals it
    oz_games {"op":"stack","id":"<place>","who":"dealer","in":"5c Jd"}   the dealer's three, by the dealer

`gfuzz` checks every deal: the seat the game names before the deal (what the session asks)
is the seat that dealt it, and says how many seats dealt and how often the deal passed.

**A deck with cards alike** (the owner's ask, 2026-11-30): `twins=<n>` on `fuzz` (durak)
and `gfuzz` puts n copies of faces by chance into the deck of every deal, named as a deal
names a second card of a face (`5c.1`); with sleights and the dealer's picks they play
through every rule:

    oz_games {"op":"fuzz","game":"durak","games":"100","seed":"7","twins":"30","sleights":"40"}
    oz_games {"op":"gfuzz","game":"poker","deals":"300","players":"8","twins":"30","sleights":"150","picks":"1","opt":"blinds=5-10"}
    oz_games {"op":"gfuzz","game":"bridge","deals":"150","players":"4","twins":"30","sleights":"150"}

## The paper, side pots, the last trick (2026-11-30)

`2026-11-30-left-open-record.md`. **The paper**: fold a game for stakes (or gather its
deck) and the paper of the game comes into a pocket (else onto the spot where the deck
lay); with it in the hands, "Прочитати"/"Read" (the left mouse button, the right trigger on
a pad) holds it up to the face and opens the sheet; "Закрити"/"Close" or Esc lowers it.

**Side pots**, by script on the bench (a game with no world) and by the window:

    oz_games {"op":"begin","game":"poker","seats":"0,1,2","stacks":"0:100,1:500,2:500","opt":"blinds=5-10","deck":"As Ad Ks Kd Qs Qd 2c 7h 9d 4c 3h"}
    oz_games {"op":"play","moves":"0 allin; 1 call; 2 call; 1 bet:200; 2 call; 1 check; 2 check; 1 check; 2 check"}
    oz_games {"op":"view","seat":"0"}     Result: 300 of the main pot to seat 0; ResultMore: 400 of the side pot to seat 1
    oz_games {"op":"begin","game":"highroll","seats":"0,1,2","stacks":"0:30,1:100,2:100","opt":"stake=100;count=2","seed":"1"}
    oz_games {"op":"play","moves":"0 throw; 1 throw; 2 throw"}

In the world: bots that wait (`bots ... on=0`) move by `ask who=bot<n> ask=act move=...`;
`whole` shows every hand and the stock, so the short stack can be the one with the best
hand. The window says the first line big and the others under it.

**The last trick**: at bridge or preferans the four (three) cards of a finished trick stay
on the table under "Взятку забирає <name>" until the next card is led.

**A saved setting reaches the players online**: the settings saved with a pose more, as the
admin's window saves them; the open window's pose switch steps to it, no reconnect:

    oz_games {"op":"posecfg","add":"ozgtest","label":"Test pose","kind":"1","gesture":"13"}
    oz_games {"op":"posecfg","drop":"ozgtest"}

## Boards and dice (2026-11-26)

The board and the can are laid out like a deck ("Choose placement", "Lay out the game"):
the board unfolds on the table, the can stands on a square of felt. The host's "Game"
button steps through the games of the set laid out: on a board chess, draughts, giveaway,
corners, long nardy and short nardy (the field turns over for nardy); on a can thousand,
dice poker, pig, high roll and perudo. The board games are for two, the dice games for two
to six. `!ozg bots` seats bots at both; a bot plays a move the game offers.

**The windows are the design canvas's** (moved in 2026-11-26,
`2026-11-26-board-window-record.md`): chess and draughts in the board's window, corners in
its own, nardy on the board's other side, the five dice games in the felt's window. A
board's piece is clicked, then a lit square (a capture of several squares square by square,
promotion asks the piece); nardy's throw and every dice game's moves are buttons. The
host's row under the moves steps "Variant" through a game's FIRST option only: whose dice
in the dice games (the host's, own, by wish), the size of corners. The other options
through the bridge:

    oz_games {"op":"ask","id":"<place>","who":"me","ask":"game","val":"thousand"}
    oz_games {"op":"ask","id":"<place>","who":"me","ask":"opt","opt":"dice","val":"own"}      host | own | wish
    oz_games {"op":"ask","id":"<place>","who":"me","ask":"opt","opt":"pits","val":"off"}      thousand: entry 50|0, pits, barrel, overtake, bolts on|off
    oz_games {"op":"ask","id":"<place>","who":"me","ask":"deal"}
    oz_games {"op":"ask","id":"<place>","who":"me","ask":"act","move":"throw"}

The games' ids: `chess`, `draughts`, `giveaway`, `corners`, `nardy_long`, `nardy_short`,
`thousand`, `dicepoker`, `pig`, `highroll`, `perudo`. Moves as the games write them:
`e2e4`, `e7e8q`; `c3-d4`, `c3:e5:c7`; nardy `m:<from>:<to>:<die>`; thousand `throw`,
`set:<positions>`, `write`; pig `throw`, `hold`.

**Own dice**: a seat that must throw its own carries a can holding enough dice (perudo is
played so only); without one the deal says who is short. The dice thrown are the real
items, in the order of their slots.

**Studying a die**: a die in the hands has "Study closely", as a card has: "Nothing found",
or the face it is loaded on and how heavily; the player knows that load from then on.

**Sleights on a board** (design §9.1): move, swap, put back, take off. Whoever has the
window open on the place is told at once and sees the squares lit; whoever does not is told
nothing. One a player every `BoardSleightMinutes` (5). The window's panel "Спритність рук"
arms one (then its squares are clicked on the board); through the bridge, `move` is
`<kind>:<a>:<b>`, the squares as in the
moves (`d8`; nardy points 1-24) and, for `back`, what is put back first: chess its letter
as a FEN writes it (`Q` a white queen, `q` a black one), draughts `w W b B`, nardy `w` or
`b`:

    oz_games {"op":"sleightcfg","board":"0"}                                          no wait between a player's sleights (a restart reads the file again)
    oz_games {"op":"ask","id":"<place>","who":"puppet3","ask":"bsleight","move":"off:d8:"}
    oz_games {"op":"ask","id":"<place>","who":"puppet3","ask":"bsleight","move":"move:e2:e5"}
    oz_games {"op":"ask","id":"<place>","who":"puppet3","ask":"bsleight","move":"swap:a1:h1"}
    oz_games {"op":"ask","id":"<place>","who":"puppet3","ask":"bsleight","move":"back:q:d8"}

**The kit's window** (design §10): `!ozg kit`, the kit in the hands, "Відкрити набір". The
middle lists the cards and dice you carry where they are (pockets, a deck, a can); a full
deck is taller than the panel: the wheel scrolls it and so does the gold bar at its right
(the thumb drags); pick a card to mark it, a die to load it on a face and a weight (the
kit works 2.3 s, then a use is spent); another's mark or load opens to you when you pick
the thing. On the stand, with the bridge: `give what=OZG_MarkTool`, `give deck=OZG_Deck_Classic`,
`give what=OZG_DiceCan_Classic`, the kit moved to the hands (`world_move`) and the action
`OZG_ActionOpenKit` (`world_action`).

**Playing a dice game yourself with bots** (dice poker, pig, high roll, perudo each have a
face of their own, the canvas's boards): lay the can, sit by the bridge, choose the game,
give yourself chips (the games for chips: dice poker, high roll), seat bots, deal, let the
bots play; open the window with `OZG_ActionWatch` (within two metres):

    oz_games {"op":"lay","at":"<x y z>","deck":"OZG_DiceCan_Classic","yaw":"180"}
    oz_games {"op":"sit","id":"<place>","who":"me","seat":"2"}
    oz_games {"op":"ask","id":"<place>","who":"me","ask":"game","val":"dicepoker"}     pig | highroll | perudo
    oz_games {"op":"ask","id":"<place>","who":"me","ask":"chips","seat":"2","val":"300"}
    oz_games {"op":"bots","id":"<place>","n":"2","on":"0"}
    oz_games {"op":"ask","id":"<place>","who":"me","ask":"deal"}
    oz_games {"op":"bots","id":"<place>","n":"0","on":"1"}

**The dice tables** (the canvas's boards of 2026-11-27; `2026-11-27-dice-tables-record.md`). A can
of dice stands at the seat that throws: each seat's own can on its own dice, the table's one can
at the seat whose throw it is on the host's. A throw is played from the view that tells of it: the
dice that lie go back into the can, the can is shaken and tipped, the dice fly out and tumble. The
window shows the new view only when they fly, and a view that comes meanwhile waits its turn
(three at most): bots that throw one after another are seen one after another. The window sounds
the throw itself -- the client's script log has `sound rattle on window` with the shake and
`sound land on window` with the flight -- and the place's `roll` is then not played on that
client; with the window shut it is (`sound roll on place <id>`).

The swap is a window over the table ("Підмінити кістку" in the action panel): step 1 the dice you
carry, a row a die (its colour, the load you know in words and as bars; four rows in sight, the
wheel for more), step 2 the dice you are about to throw, by their places; "Підкласти" comes alive
once both are picked. It opens when a throw is your next move (perudo: in your turn before the
round's first bid, and the die lies from the next round; nardy: before your throw). You see your
own swap as a die hopping from your plate into the can and the one taken out hopping back. A
player who noticed sees the same with an orange ring, the can's foot pulsing and a note, and from
then an eye on that die while it lies in the can. Until it is thrown the die shows in the can's
mouth as the die it replaced to everybody who did not see it go in; once thrown everybody sees it
as it is. Every die on the felt shows its own colour. Give yourself dice to carry with
`give what=OZG_Die_Red` (or `OZG_Die`, the white one, `OZG_Die_Black`, `OZG_Die_Stalker`) and load
one with `loaddie`. The swap's window offers only dice carried apart from the game (the
owner, 2026-11-27): no die of a can the game is thrown from, the ones it does not throw
included -- pig throws one die of a can's five, high roll two or three, nardy two. `dice
who=me` says where each die lies, `[can <key>]` or `[loose]`; an ask that names a die of the
can in play is refused (`refused STR_OZG_SAY_DSWAP_NO_DIE`), and after a swap the can holds
as many dice as before. A swap into your own can works wherever the can lies (a pocket, a backpack).
The die that goes out needs a free place in your pockets: with none the swap
is refused (`refused STR_OZG_SAY_DSWAP_NO_ROOM`) and the note says so (give yourself dice until
`give` answers 0 to see it; `world_move` of a thing to the ground frees a place -- on the diag
stand every `world_move` writes a vanilla NULL pointer of
`DayZPlayerInventory.OnHandleStoredJunctureData` into the server's and the client's logs, and the
verdicts of that boot fail on it).

**The can and the dice you throw** (design §8.1): "Банка й кості" above the swap's button, and
in the table's panel between games. Step 1 is the cans you may throw from -- your own that hold
enough dice, by wish the one laid out too --, step 2 the dice of the can chosen, as many as the
game throws ringed gold. The can before the deal, the dice before the deal and before each throw
of your own; nothing of it is a sleight. To see it: carry two cans (`give what=OZG_DiceCan_Stalker`
beside a classic one; `dice who=me keep=3` deletes loose dice when the pockets are full), choose
pig, high roll (`opt count` 1 to 3) or nardy, `opt dice` `wish`.

    oz_games {"op":"dice","who":"me","cans":"1"}                          your cans: key, lasting id, dice
    oz_games {"op":"ask","id":"<place>","who":"me","ask":"dpick","key":"<can key>","move":"<die>,<die>"}   before a deal: the can and the dice
    oz_games {"op":"ask","id":"<place>","who":"me","ask":"dpick","key":"host","move":""}                   the one laid out, its first dice
    oz_games {"op":"ask","id":"<place>","who":"me","ask":"dpick","key":"","move":"<die>"}                  in a game, before your throw: the dice alone

The server's debug log has `dice: seat <n> throws <keys> of <can>` at each deal and `dice-pick:`
at each choice; refusals are `STR_OZG_SAY_DPICK_NOT_NOW` (not your throw), `_CAN` (another can in
a game, or one the game's dice do not allow), `_FEW`, `_COUNT`. A choice outlives a restart: stop
the server in mid-game, start it, open the window and read the `dice:` lines.

A loaded face noticed is said with the throw that showed it: the note waits for the dice to fly,
and the die carries its badge from then. In perudo the dice are noticed when they are opened: the
server's log (debug) has `a throw under the cans kept: <n> dice` at a round's throw and
`the dice under the cans opened: <n> kept` with the `notice-load` lines at the showdown.

A bot's swap and throw, to watch them (a bot needs jeans before it can carry a die or a can):

    oz_games {"op":"bots","id":"<place>","n":"2","on":"0"}                             two bots that wait to be told
    oz_games {"op":"give","who":"bot1","what":"Jeans_Blue"}
    oz_games {"op":"give","who":"bot1","what":"OZG_Die_Red"}                           OZG_DiceCan_Classic | OZG_DiceCan_Stalker: a can of its own (own dice, perudo)
    oz_games {"op":"dice","who":"bot1"}                                               its dice: key=face@weight
    oz_games {"op":"loaddie","who":"bot1","key":"<key>","face":"6","step":"3","force":"1"}
    oz_games {"op":"noticecfg","loaded":"100","swaps":"9","swapshow":"100"}            every load noticed, nine swaps a game, every swap shows (swapshow=0: none does); a restart puts the file's numbers back
    oz_games {"op":"ask","id":"<place>","who":"bot1","ask":"dswap","seat":"0","key":"<key>"}       its die for the first die it throws
    oz_games {"op":"ask","id":"<place>","who":"bot1","ask":"act","move":"throw","after":"1500"}    a move so many ms later: time to look (moves only, not dswap)
    oz_games {"op":"ask","id":"<place>","who":"bot1","ask":"act","move":"dudo","after":"3000"}     perudo's showdown

A game left in play through a restart: its window, opened before any move, reads the seats' dice
again (the player's own can at his seat, "своя кістка", his dice in the swap's step 2); a seat
whose player is not back yet stands with the host's can until he is.

**Thousand**: throw, then click the dice on the felt that score (a one, a five, three of a
kind, a straight): they rise with a gold outline, and "Відкласти обрані" comes alive when
what is picked scores.

**The rarer states of the four faces**, each a few bridge calls from a deal:

    oz_games {"op":"bots","id":"<place>","n":"5","on":"0"}                 six seats with you: high roll's cards three a row, pig's smaller die
    oz_games {"op":"auto","id":"<place>","n":"6"}                           so many moves by whoever is to move (you too); high roll of six: `st=1` after six throws is a tie, the others' cards dim
    oz_games {"op":"ask","id":"<place>","who":"me","ask":"kick","seat":"4","how":"discard"}   a seat out of the game: pig's row dims, the log says the seat is out
    oz_games {"op":"ask","id":"<place>","who":"me","ask":"act","move":"raise:10"}             dice poker, in your turn to bet; then
    oz_games {"op":"ask","id":"<place>","who":"bot3","ask":"act","move":"fold"}               the next seat folds: its card dims (the bots' ids are in `seats`)
    oz_games {"op":"give","who":"bot1","what":"OZG_DiceCan_Classic"}       perudo: every bot needs a can of its own before the deal

Perudo of four played by `auto` in lots of twenty reaches a player with one die (palifico:
the other faces dim) and a player out in sixty to seventy moves.

**The owner's window and the other language**: `client_start(window=[3840, 1600])` is 1.48
pixels a unit, where the rounded boxes and the bold atlas show what 1920 x 1080 hides;
`client_start(language="English")` writes the language into the client's `DayZ.cfg`, and
`client_start(language="Russian")` puts the Ukrainian texts back (the engine's "Russian"
slot carries them).

The games' own views can be read without a client on the bench: `begin game=perudo
seats=0,2,6`, `play moves=0 bid:3:4; 2 dudo`, `view seat=6` (both halves into
`profiles\OpenZone\games_view.txt`; the zones `dpoker`, `pig`, `highroll`, `perudo`,
`perudo_open` are what the faces draw).

**Looking at a board as a watcher**, one person and bots: `lay at="x y z" deck=OZG_Board_Classic`
(or `OZG_Board_Stalker`, `OZG_DiceCan_Classic`), `bots id= n=2 on=0`, the host bot's `ask ...
ask=game val=corners` and `ask=deal`, `bots id= n=0 on=1`; stand within two metres of the
place and take `OZG_ActionWatch`. After a restart the bots of the old places are gone but
their seats are kept: a new place's `bots` skips the old bots' names (call it again until
it seats as many as wanted).

**Loading and swapping dice** (design §9.2, §10). A loaded die shows its face `LoadWeights` percent of its throws
(30, 50, 70); a die loaded by somebody else and unknown to the loader opens to him for free.
A swap, on the player's throw: a die he carries for one of the dice he is about to throw
(`seat` is its place among them, 0 first); one a throw, `DiceSwaps` (2) a game; it shows at
`ChanceDiceSwap` (30%), and then every other seated player rolls `SpotPercent`. After a
throw in which a loaded die showed its face, every other seated player notices it at
`NoticeLoaded` (4) times the load's step (1 to 3) percent; perudo's dice, thrown under the cans,
are noticed at the showdown.

    oz_games {"op":"dice","who":"me"}                                     the dice you carry: key=face@weight, and whether you know it
    oz_games {"op":"dice","id":"<place>"}                                 the dice of the set laid out, in their slots' order
    oz_games {"op":"loaddie","who":"me","key":"<key>","face":"6","step":"3"}            with the kit you carry (force=1: without one)
    oz_games {"op":"ask","id":"<place>","who":"me","ask":"dswap","seat":"0","key":"<key>"}   your die for the first die you throw
    oz_games {"op":"noticecfg","loaded":"100","swaps":"5","swapshow":"100"}  every loaded face noticed, five swaps a game, every swap shows
    oz_games {"op":"whole","id":"<place>"}                                every die thrown so far, and the scores

The server's log has a line for each: `sleight: <id> seat <n> <kind> ...` (a board's and
the dice swap: `dice-swap <out> for <in>`, with the rolls), `load: <id> loaded <key> on
<face> at <weight>%`, `load-open: <id> opened <key> ...`, `notice-load: <id> noticed <key>
...`. A puppet needs jeans (`give what=Jeans_Blue`) before it can carry a die.

**The rules alone, by script**: `gfuzz` plays every one of the eleven (`wild=0`: the bots
alone, which play a board game to its end; `reload=` how often a save is loaded back, 7 by
default: long games want more, a thousand of three runs to 2300 moves); `perft` counts
chess's move paths against the published numbers; `dperft` draughts' (and lists the moves
of a position); `begin ... pos=` starts a board game from a position (chess a FEN, the rest
64 letters of `.wWbB` and `w` or `b`):

    oz_games {"op":"gfuzz","game":"draughts","deals":"200","wild":"0"}
    oz_games {"op":"gfuzz","game":"thousand","deals":"2","players":"3","reload":"150"}
    oz_games {"op":"perft","depth":"4"}
    oz_games {"op":"dperft","depth":"6"}
    oz_games {"op":"splitlen","n":"9000","parts":"2"}     what string.Split makes of long parts

The numbers of 2026-11-26 are in `2026-11-26-boards-and-dice-record.md`.

## The games in the OpenZone window of VPP

With VPP Admin Tools loaded (the module comes with the games themselves and the core's
window with the core; the NHChernobyl stand loads VPP):

1. Click into the client's window once (keys reach a freshly started client only after
   that), then **End** (VPP's admin mode; it may already be on) and **Home** (VPP's panel;
   on the diag client Home also toggles the free camera).
2. The OpenZone button (the OZ-COM sign) on VPP's toolbar opens the series' window; the
   rail on its left has the module **Ігри / Games**.
3. **Налаштування**: a tick for every game (switch one off, and the host's "Game" button
   skips it), the table, presence, time, the mod's detailed log. **Шулерство**: card
   sharping on or off, the marks, noticing (the line under it works the chance out of the
   three boxes), sleight of hand, the chances of being seen; and the numbers of boards and
   dice (2026-11-27): **Заряджені кості** (how often a die loaded a little, well and
   heavily shows its face -- `LoadWeights` as three boxes -- and `NoticeLoaded`, with a line
   that works out the chance for each of the three), **Підміна кістки** (`DiceSwaps`, 0 for
   none, and `ChanceDiceSwap`) and **Дошки** (`BoardSleightMinutes`, 0 for no wait). **Пози**: the list, a card,
   higher / lower / new / delete, and the checks (the last asks this client whether it has
   the pose's gesture). **Файли конфігів**: the same file raw.
4. Change something on any page: the bar at the bottom of all three names it in the alert
   colour. "Зберегти / Save" asks on the window's strip; "yes" sends the file, the journal
   says it was applied, the boxes read it back. A box out of the server's bounds (most
   seats outside 2 to 12, a percent above 100, who sees nearer than who plays) is refused
   with the rule named, and nothing is sent.
5. A player online gets the saved settings at once (the core's sync packet is sent to
   everyone): a pose added shows in his window's pose switch without reconnecting. So do
   the two numbers his windows word: save `LoadWeights` 30, 50, 80 and the swap's window
   (and the kit's) says "важко, 8 з 10"; save `BoardSleightMinutes` 7 and a board's window
   says "Одна хитрість на 7 хвилин". The swaps left ("лишилось 3 з 5") come with the game's
   own view.
6. **Ядро › Огляд** has the card **Ігри**: games on, games laid out, being played, players
   seated, card sharping, and the settings' problems.

## The verb for scripts

The same and more through the MCP bridge, `world_exec(verb="oz_games", args={"op": ...})`:
`ring`, `level`, `lay`, `places`, `sess`, `seats`, `puppet`, `move`, `ask`, `sit`,
`ticks`, `gather`, `hand`, `give`, `chat`, `bots`, `auto`, `face`, `sound`, `shake`, and
for the cards `cards` (the deck a player carries, counted), `pull` (cards of the named
faces out of a carried deck or a laid-out one, and gone), `undeck` (a player's decks
deleted), `stuff` (cards of a face and a look into a laid-out game: the deck's free slots, then beside
it), `held` (what a place holds: its deck, and how many cards beside it), `loose` (the
cards lying on the ground near a point; `sweep=1` deletes them). For the things in the hands:
`hold` and `doll` (above). For noticing:
`noticecfg`, `noticer`, `notices`, `whole` and `redeal` (above); for the boards and dice
`dice`, `loaddie`, `perft`, `dperft`, `split` and `splitlen` (above). `lay` takes `deck=`
(a deck's class), `give` too. The header of each op in
`OpenZone_Games_Bridge/scripts/5_Mission/OpenZone_Games_Bridge/OZG_WorldOps.c` says what
it takes. The ops of the rules alone (`begin`, `play`, `fuzz`, `heard` and the rest) are
in the plan of phase 1; `begin` now takes `cards=` and `looks=`, the cards a deal is dealt
from and the looks of their backs, as a session hands them over. `auto` plays fifteen
to twenty moves a call (a session lets a player make so many a second): ask again
until the session says `st=2`.

## A table set out to be looked at

`stage` (`OpenZone_Games_Bridge/.../OZG_Stage.c`) changes a running game so that the
window shows what is wanted, without playing to it: `hand=n` (the seat `seat`, 0 by
default, holds n cards), `fan=n fanseat=k` (another seat holds n, a fan of n backs),
`table=n` (the bout is n cards: (n + 1) / 2 attack cards, n / 2 of them beaten). It goes
through the game's own state (`SaveState`/`LoadState`): every card added is a further copy
of a face written into the deal, every card taken away goes to the discards, so the
game's soundness check holds. The rules' limit is not checked: `table=24` lays more than
durak ever does. Fold the game after looking.

    world_exec verb=oz_games args={"op":"stage","id":"<place>","table":"12"}
    world_exec verb=oz_games args={"op":"stage","id":"<place>","hand":"24","fan":"24","fanseat":"2"}

The bout of real play grows best from a deck of few ranks: `pull` every card from the
nine up out of a laid-out game and `stuff` two more copies of each six, seven and eight;
then almost every card can be thrown in (3, 6 and 9 cards were seen so, 2026-11-25).

## Poses with the fan (2026-11-30)

Every pose at a game holds the fan up before the chest (record:
[2026-11-30-poses-record.md](2026-11-30-poses-record.md)). The fan comes to a seated player with
cards and empty hands: after a fold the deck lands in the folder's hands, so free them first.

    world_move class_name=hands to=ground                                     the deck out of the hands
    world_exec verb=oz_games args={"op":"lay","at":"<x y z>"}                 a floor place: sitting seats
    world_exec verb=oz_games args={"op":"sit","id":"<place>","who":"me","seat":"0"}
    world_exec verb=oz_games args={"op":"bots","id":"<place>","n":"1","on":"0"}
    world_exec verb=oz_games args={"op":"ask","id":"<place>","who":"me","ask":"deal"}

Open the game's window once ([J]): the view it gets seats the body in the first pose. The pose
button (`OZG_BtnPose`, `ui_click path=1.51 expect_name=OZG_BtnPose`) steps cross-legged, legs
out, by the fire, squatting; the client log says `pose <id> taken`. [V] switches to the third
person; in a sitting gesture the right stick swings the camera round the body. The bot stands:
it shows the standing pose from the front.

The frames of the held item, to measure a grip:

    world_exec verb=tgp args={"op":"ask","do":"grip","text":"near:RightHand_Dummy"}   then
    world_exec verb=tgp args={"op":"told"}                                            the client's answer
    world_exec verb=tgp args={"op":"ask","do":"grip","text":"near:item"}              the item's GetTransform
    world_exec verb=oz_games args={"op":"grip","who":"bot1"}                          the server's view

The clips are made by `tools/make_fan_clips.py` with the dayz MCP's Python (it needs that
project's codec): `<mcp>/.venv/Scripts/python.exe tools/make_fan_clips.py`. Run
`tools/make_grips.py` first when a grip changed: the fan's clips aim the hand by the fan's grip.

**Every sitting pose on bots, one after another** (2026-11-30): seat two bots, let them deal, stop
them (they keep their cards and hold fans), then the tour -- cross-legged, legs out, by the fire,
squatting, each held `secs` seconds, getting up between. A just laid place may answer `seated:`
with nobody to the first `bots`; ask again.

    world_exec verb=oz_games args={"op":"lay","at":"<x y z>"}
    world_exec verb=oz_games args={"op":"bots","id":"<place>","n":"2","on":"1"}   the bots sit and deal
    world_exec verb=oz_games args={"op":"bots","id":"<place>","n":"0","on":"0"}   they stop, cards in hand
    world_exec verb=oz_games args={"op":"posetour","who":"bot1,bot2","secs":"5"}  the server log says each step

**A thing in a bot's hands, to look at its grip**: `hold` deletes what the bot holds and puts the
class into its hands (a class that does not exist leaves them empty).

    world_exec verb=oz_games args={"op":"hold","who":"bot1","what":"OZG_Board_Classic"}
    ... OZG_DiceCan_Classic, OZG_Die, OZG_Chess_Classic_wK, OZG_Chess_Stalker_wK, OZG_Disc_Classic_W

The grips are made by `tools/make_grips.py` (the same Python): `ozg_grip_fan`, `ozg_grip_board`,
`ozg_grip_die`, `ozg_grip_piece`, `ozg_grip_rest` in `OpenZone_Games/anims/grips/`; `OZG_Hand.c`
registers them.

**The squat with the hands empty** (2026-12-01): a seated player with no fan who crouches gets the
invisible `OZG_Rest` into his hands within a second, and the crouch plays the mod's squat; standing
up takes it away. At a board, with bots that do not play:

    world_exec verb=oz_games args={"op":"lay","at":"<x y z>","deck":"OZG_Board_Classic","yaw":"90"}
    world_exec verb=oz_games args={"op":"bots","id":"<place>","n":"2","on":"0"}
    world_exec verb=oz_games args={"op":"posetour","who":"<bot ids>","secs":"10"}    the squat last
    world_exec verb=oz_games args={"op":"grip","who":"<bot id>"}                    item=OZG_Rest while it squats

The bots crouch between the sitting poses too, so they hold it from the first get-up on and sit
down with it (legs out and by the fire let it, as they let the fan). Its clip is
`ozg_rest_squat` of `tools/make_fan_clips.py`. The bot ids go on from the last one the server
made; after a restart they start again at `bot1`, and ids the old places still keep are skipped
(`seats` shows who holds a place's seats).

## Pieces in flight, durak's pause and its journal (2026-12-02)

Record: `2026-12-02-flights-and-durak-pause-record.md`.

**Pieces fly in the board's window** (chess, draughts, giveaway; corners shares the field) and
on nardy's: the piece rises off its square and lands on the next one, a capture of several
squares stopping on every square it lands on; a piece taken fades as the flier passes over
it, or as the move lands (a plain capture, en passant); a pawn promoted or a man crowned
turns into its new picture as it lands; a castling's rook flies too. At nardy a disc flies
from point to point, a disc hit flies to the bar as the mover lands, a disc enters from the
bar and one borne off flies into its tray. What moved and is not the move the server tells (a
sleight) flies straight from the nearest square the same kind of piece left. With the
window open and a bot that waits, make the bot's moves yourself; `after` puts an ask off by
that many ms, time to start a capture of the screen:

    oz_games {"op":"lay","at":"<x y z>","deck":"OZG_Board_Classic"}                       OZG_Board_Stalker: the stalker set
    oz_games {"op":"bots","id":"<place>","n":"1","on":"0"}
    oz_games {"op":"seats","id":"<place>"}                                                the bot's id
    oz_games {"op":"ask","id":"<place>","ask":"game","val":"draughts"}                    chess, giveaway, nardy_long ...
    oz_games {"op":"ask","id":"<place>","ask":"deal"}
    oz_games {"op":"ask","id":"<place>","who":"<bot>","ask":"act","move":"c3:e5:c7:a5","after":"2000"}

A capture of several is set up by sleights first (`sleightcfg board=0`, then `bsleight`
`off:`, `back:` and `move:` as in "Sleights on a board" above). The pictures of a piece in
the air rise over the others; the client's script log says nothing of a board's flights.

**A draughts king** is the disc turned over, its crown up, as the piece in the world (not a
disc on a disc): crown a man (a move onto the far rank) or put one back with
`back:W:<square>` / `back:B:<square>`. **The stalker set**: every figure stands in the
classic piece's shape, dark at 62% (it was 36%): lay `OZG_Board_Stalker` and choose chess.

**Durak, beaten off**: when everything on the table is beaten and nobody may throw in, the
table lies as it is for a moment, the status says "Бито" / "Beaten off" and a move is
refused ("Бито: стіл зараз піде у відбій"); then it goes to the discards. A table taken goes
at once. The pause is `DiscardPauseSeconds` (default 3, 0 at once, at most 30), in VPP:
"Ігри" -> "Налаштування" -> "Час", the last row; the session counts it on its tick of a
second, so 3 lie 3 to 4 seconds. The case the owner named, the defence that leaves nothing
to throw in, with a bot attacking and you defending (`hand` says what each seat holds; pick
an attack whose rank and the rank that beats it the bot holds no more of):

    oz_games {"op":"ask","id":"<place>","ask":"game","val":"durak"}
    oz_games {"op":"ask","id":"<place>","ask":"deal"}
    oz_games {"op":"hand","id":"<place>","seat":"<n>"}                                    Held, and what it may play
    oz_games {"op":"ask","id":"<place>","who":"<bot>","ask":"act","move":"a:9s"}
    oz_games {"op":"ask","id":"<place>","ask":"act","move":"d:Js:1","after":"2000"}
    oz_games {"op":"sess","id":"<place>"}                                                 waits=- while it lies

A shot taken the moment the move is made catches the card still at its place in the hand:
it flies 0.35 s (the client's script log: `dbg: flights rev <n>: laid 1`, then
`dbg: flights: all landed`).

**Durak's journal** shows the bout being played alone: it begins again after a bout beaten
off or taken and after a deal, and a seat that left with its cards begins it with its own
line. The game still keeps every line: the bout's end is `say STR_OZG_DURAK_SAID_SWEPT` or
`say STR_OZG_DURAK_SAID_TAKEN` in the view's log.
