# The paper read, side pots told, and the rest of "Left open" (2026-11-30)

The owner, before the push (in Russian; here in English): "show me the paper with the
results first, can it be read at all?", then "it can't be read", "I don't want to switch it
on for the whole server, for any paper", "let's check everything from Left open" (the
stakes record's §5), "do other games besides poker have side pots? did we check them there?
side pots must be written too" -- "now only what the main pot won is announced", "and the
paper's animation is not 'switch on' but simply raise it to the face", "let's check 8 players
now" (the paper of a game of eight), "the paper spawns not under the spot where the deck
lay". And on the hand with the cards: "ideally raise it in all the animations, can that be
done?" -- "let's put that off until after all the fixes".

## 1. The paper of a game for stakes

- **The mod's own paper.** DayZ keeps the note's read action and window but registers
  neither (`ActionReadPaper` is marked deprecated, `NoteMenu` is a placeholder), so the
  game's `Paper` cannot be read. Since the owner wants no other paper of a server made
  readable, the paper of a game is `OZG_GamePaper` (a `Paper`, `config.cpp`; in
  `docs/examples/types-openzone-games.xml`), with "Read" of its own.
- **Read = held up to the face** (`OZG_ActionReadPaper`, `OZG_GamePaper.c`): a continuous
  action on the game's own note animation (`CMD_ACTIONFB_VIEWNOTE`, standing, crouching or
  prone), started by one click (`DefaultActionInput`: a single-click input never ends a
  continuous action by itself), with `CAContinuousTime(-1)` so it lasts. Once the paper is
  up (the callback's `STATE_LOOP_LOOP`) the server sends the text (`OZG_Const.OP_PAPER`).
  The paper comes down when its window is shut (`OnUpdateClient` asks
  `RequestEndAction`; `OnEndRequest` ends it as a held action ends when its key is let go),
  or after 8 s with no window; the window closes when the action ends for any reason.
  The window opens only while the paper is being read.
- **The window** (`OZG_PaperMenu`, `ozg_paper.layout`, a line `ozg_paper_line.layout`): a
  cream sheet over the dimmed screen, the text in the typewriter face, "Закрити"/"Close"
  and Esc. The first window cut the last line: a `MultilineTextWidget` draws a bitmap face
  at its own size whatever it is told (the `dayz-modding` skill, gui-layouts "Wrapped
  text"), 16 px a letter and 30 a line here. So the text is set a `TextWidget` a line
  (those scale with the screen), wrapped by the window itself (every letter as wide), and
  the sheet is as wide as the longest line between 520 and 880 units ("OpenZone Games:
  Texas hold'em / Техаський холдем" on one line). Seen on the stand: a game of three and
  a game of eight (twelve lines), whole.
- **Where it goes.** Into a pocket of whoever folded or gathered, never the hands: a
  player's `CreateInInventory` takes the hands when no pocket has room
  (`humaninventory.c`), and the deck, which goes into free hands next, was then left on
  the ground. Else onto the spot where the deck lay: the engine had set it down 2-3 m
  aside once with the folder a metre off; a paper set aside is put back on the spot, at
  the height it was given, and `PlaceOnSurface`. Seen: a puppet with no pockets folding --
  the paper at the deck's very spot; the stand's player folding -- the paper in the
  T-shirt's pocket, the deck in the hands.

## 2. Side pots

- **Hold'em** (`OZG_Poker.Showdown`, `PotLines`): the pots as before (by the stakes still
  in), each kept with who took what of it (`OZG_PokerPots`). One pot played for: a line a
  winner, as before. Side pots: a line a pot and taker -- "X takes N of the main pot
  (hand)", "... of the side pot", numbered when there are several. A pot only its one
  payer covered is his bet nobody matched: "X takes back N: nobody matched the bet", and
  no win (the plate's "won" leaves it out). The window: the first line big as before, the
  others under it (`OZG_GPublic.ResultMore`, at most four), the status line moved under
  them and "У вас: ..." hidden (they lay over each other). The log has every line.
- **Dice poker and high roll** had no side pots: the winner took the whole pot even with
  less in it. Now `OZG_DiceGame.DgSharePot` shares it level by level of what each put in,
  as hold'em does: the winner takes what he covered; a level above it goes to the best of
  the seats that covered it and are still in the game, shared on a tie; a level only its
  payer covered goes back. "Best": dice poker -- more rounds won; high roll -- whoever
  stayed longer in the throwing (a tie's throws again), then the last throw. When one seat
  took everything played for, the end words stay as before ("X takes the pot: N").
- **Ochko** needs none: each player plays the banker's bank alone.
- **Seen.** Bench (`begin ... stacks=`): one side pot (300 to the short AA, 400 to KK of
  KK/QQ, 1100 of 1100); two side pots (400, 600 numbered 1, 600 numbered 2, 1600 of 1600);
  a bet nobody matched (200 taken, 200 back); high roll with a short stake (90 main to the
  short 12, 140 side to 11 over 8, 230 of 230). `gfuzz`: hold'em 300 deals of 8 (470
  rebuys), dice poker 200 deals on 60-chip stacks, high roll 300 deals on 30 chips at a
  stake of 20 -- 0 defects. The stand, UA and EN: "Survivor takes 3010 of the main pot (a
  straight)", "Ostap takes 800 of the side pot (three of a kind)", "Ostap takes back 300:
  nobody matched the bet".

## 3. The rest of "Left open"

- **A saved setting in a player's window**: the stand op `posecfg` saves the settings
  with a pose more through `OZG_SettingsApplier`, as the admin's window does; the server
  wrote `sync: re-sent to 1 player(s): games settings edited`, and the pose switch of the
  open window stepped to "Поза: Test pose" with no reconnect. The pose was taken out again.
- **A finished trick** (bridge, preferans) stays on the table to be seen until the next
  card is led: "Взятку забирає X" / "X takes the trick" over the four (three) cards, who
  laid each under them (`LastCards`, `LastBy`, `LastWinner` in the state, guarded on load;
  only a sight -- the cards are in `Played`). Bench and window seen; `gfuzz` bridge 150 deals,
  preferans 300 deals (saves reloaded) -- 0 defects.
- **The lines of moves keep their player**: the session stamps a move "<seat> <move>"
  with "|<name>" and turns every seat in the game's words ("s:<n>") into the name of its
  player then ("p:<name>", `OZG_Session.LogNamed`); the window words the stamp, and a line
  of before by the seat as ever. Seen in a session's file: `0 a:6d|Andriy`,
  `4 d:9d:1|Borys`. A takeover itself was not played to the end live (a kept seat turns
  "left" only after its wait).
- **The mockup's design canvas** (https://claude.ai/artifact/9KAXNNgULuUVFbHBBv8Fze)
  republished from its source, version 56: the three Games boards new (a row of their
  own), the other boards brought up to their source.

## 4. Stand tools

- `begin ... stacks=<seat>:<chips>,..` on the bench: uneven stacks for a game for stakes.
- `posecfg add=<id> [label= kind= stance= gesture=] | drop=<id>`: the settings saved with
  a pose more or less, as the admin's window saves them.

## 5. Left open

- The hand with the cards raised while standing and in every pose: the owner's word, put
  off until after the fixes.
- "When a player folds at hold'em, the cards he folded show with those he had before": not
  reproduced; the owner was asked where he saw it.
- A takeover in mid-deal played to the end on the stand.

## 6. Published

The owner, after the report: "if everything is ready, push to the repo and to the Workshop".

- GitHub: `82c9be9..648c1de` (`9e23a3d` this record's work, `648c1de` the release text).
- Workshop 3845773524 from the `dayz` MCP: the build of `648c1de`, version 0.4, 24 025 189 B
  in 15 s; the change note in English and Ukrainian; two pictures added to the strip (the
  hold'em dealer's frame with the sleights, `shot17.en`, `shot18.uk`; eighteen in all); the
  page 7 984 B of the 8 000 allowed (the dealer by the rules, the open hand, sleights at
  every card game, every pot told). Read back through the API: the size, the update time
  and the page as sent.
- The VPP glue 3845883015 was not uploaded: its pbo did not change.
