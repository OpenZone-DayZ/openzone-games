# Showing one's hand at a card game (2026-11-30)

The owner's ask, in English: at the card games, where it applies, a "show my
cards" function, so that everybody at the table sees your cards of the current
deal. Asked whether a shown hand can be closed again: yes, it can, and a new
deal closes it by itself.

## The rule

1. **Who.** A player dealt into the deal, on his seat and near the place (the
   radius a move needs), whose hand holds cards that lie face down for the
   others. Watchers have no hand; the stand's bots never do it by themselves.
2. **When.** From the deal to the next deal, the end of the deal included: a
   player who took a pot unseen may show what he held.
3. **What.** Opened, every card of the hand lies face up for everybody who sees
   the table, players and watchers alike, and so does every card that comes
   into it later (a draw, cards taken, the talon). Closed, the hand lies face
   down again. A new deal starts with every hand closed.
4. **Where the rules lay a hand open already** -- ochko's banker and a settled
   ochko seat, the hold'em showdown, the bridge dummy, an open whist at
   preferans -- there is nothing to open or to close and the window offers
   neither. A hand opened by choice that the rules open later stays open by the
   rules.
5. **Games.** Durak, ochko, hold'em, preferans, bridge. No board and no dice game.
6. **Heard and written.** The log says "<name>: shows the cards" or "<name>:
   hides the cards"; the place hears a card turned up or the cards picked up.
7. **The card sharp.** The cards of an open hand are faces: a reader's marks on
   their backs are not drawn while it is open, a noticer sees his signs on the
   faces as on any face-up card. Sleights have no rule of their own here: a
   sleight on an open hand changes faces everybody sees.
8. **A restart** keeps an open hand open: the choice is part of the game's state.

## The server

- `OZG_Game.ShowState(seat)`: 0 nothing to open or close, 1 the hand may be
  opened, 2 the player opened it and may close it. `OZG_Game.ShowHand(seat,
  open, refusal)` does it. A game without hands keeps the base's 0 and refusal.
- `OZG_CardGame` (ochko, hold'em, preferans, bridge): the games' `HiddenAt` and
  `ShownAt` stay what the rules lay face down and face up; the base's
  `FaceDownAt` and `FaceUpAt` add the choice, and everything the base makes of a
  hand (the table view, the own half, reads, notices) asks those. The choice is
  a list of seat indices, `ShownHands`, on each game's state.
- Durak keeps its own view: the same list on `OZG_DurakState`; an open seat's
  public part carries `Faces` and `FaceLooks` instead of `Backs`.
- **Why the list sits on the state and not on the seat.** A session saved
  before this change has no such field. The state is made with `new` before the
  JSON is read into it, so a field the file lacks keeps its constructor's value;
  a seat is an array element the loader allocates, and a field it lacks would be
  raw memory (dayz-modding, persistence-networking.md). No save version changes,
  and a game in progress when a server updates loads with every hand closed.
- The session's ops `show` and `hide` (`OZG_Const.OP_SHOW`, `OP_HIDE`): a seat
  dealt in, a game on the table (playing or finished), the player present; the
  log line `say STR_OZG_LOG_SHOW|s:<seat>` (or `_HIDE`), then the change is
  saved, heard and pushed like a move. The view's head carries the state for
  its player (`OZG_WView.ShowHand`).

## The window

- One button under the moment's buttons, right of the hand, where the moves'
  buttons stack: "Відкрити карти" arms it, "Так, відкрити" (lit) sends it, any
  other click takes the arming back; "Закрити карти" closes with one click.
- The player's own plate adds "карти відкриті" while his hand lies face up for
  the table, by choice or by the rules.
- Durak draws an open seat's fan face up, sorted as the player's own hand, a
  little larger than backs (as the later games draw a dummy), with the signs the
  player notices on the faces; the flights know an open seat's cards: what it
  lays flies as a face from its place in the fan, what it draws or takes lands
  face up at its own place.

## Record (2026-11-30)

Built in one session, the owner's two words above taken as the whole spec. Where the
button stands was asked and not answered; it went where the question recommended it.

**What was decided beyond the owner's words** (each the owner may undo):

1. The button stands under the moves' buttons, right of the hand (`MomentY` plus one
   step), on the line of the player's own plate; opening takes two clicks, closing one.
2. A hand may be shown after the deal's end too, until the next deal (a pot taken unseen
   may be shown).
3. Watchers see an open hand: it lies on the table.
4. Sleights keep no rule of their own: a sleight on an open hand changes faces that
   everybody sees.
5. The stand's bots never show a hand by themselves; `ask ... ask=show|hide` makes one.
6. Durak's open fan is drawn sorted as the player's own hand and 1.25 times the size of a
   back, as the later games draw a dummy; the signs a player notices are drawn on the faces
   of every open fan, the dummy's included (the later games drew none there before).
7. The own plate says "cards shown" whenever the hand lies face up for the table, a dummy
   and a showdown included, and grows to hold its line in durak too.
8. Heard: a card turned up (the trump's sound) when a hand opens, the deck picked up when
   it closes.

**Measured on the stand** (NHChernobyl, instance 84, diag 1.30):

- `fuzz durak games=200 show=120 drop=5 sleights=20`: 27 462 moves, hands opened 1303,
  closed 924, 766 wrong asks refused, 0 defects, every view checked after every change.
- `gfuzz show=150`: ochko 300 deals of 5 (opened 126, closed 7), hold'em 300 of 6 (365,
  56), preferans 150 of 3 (430, 214), bridge 150 of 4 (533, 271): 0 defects, saves loading
  back with the hands open; perudo and chess: nothing to open, every ask refused, 0 defects.
- In the window: durak in the stalkers' look in Ukrainian at 1920x1080 (arming, showing,
  the plate, the log, two bots' hands face up at the top and at the side, fourteen moves
  played with hands open -- drawn and taken cards face up -- and hiding); a restart in mid-
  deal kept the two bots' hands open, seen in English; hold'em in the classic look in
  English at 1920x1080 (the button under "All in", "Call", "Fold"; showing and hiding; at
  the showdown no button and the plate "cards shown") and in Ukrainian at 3840x1600, where a
  new deal had closed the hand shown in the deal before. Server and client verdicts clean;
  the server log has a line for the admin per change (`hand: <id> showed the cards of seat
  <n>, place <id>`).

**Not seen**: the sounds by ear (the diag client writes no script log, and nothing else
says a sound played); the flights of an open durak hand frame by frame (only where they
end); a second live player looking at one's own open hand (it is drawn as a bot's is). The
fan in a character's hands in the world stays backs outwards: cards and dice seen in the
world are the boards design's phase 6, "not now".
