// The games after durak played by chance (stakes-and-games design §1): a
// string of deals of one game, the hint of each handed to the next, every
// move picked by the game's own bot or by chance among the moves the game
// offers, and the state checked after every move -- the cards (Sound), the
// chips (a game that uses stakes never makes nor loses any), both halves of
// the view, and a save that loads back.
//
//   oz_games {"op":"gfuzz","game":"poker","deals":"200","players":"6",
//             "chips":"1000","seed":"1","opt":"blinds=5-10"}
class OZG_GFuzz
{
    static const int MOVE_LIMIT = 4000;

    static bool Run(map<string, string> args, out string detail)
    {
        string id = OZG_VerbOps.Arg(args, "game", "ochko");
        OZG_Game sample = OZG_Games.Sample(id);
        if (!sample)
        {
            detail = "no game '" + id + "' is registered; known: " + OZG_Bench.KnownGames();
            return false;
        }
        int deals = OZG_VerbOps.Arg(args, "deals", "50").ToInt();
        if (deals < 1)
            deals = 1;
        if (deals > 2000)
            deals = 2000;
        int players = OZG_VerbOps.Arg(args, "players", "0").ToInt();
        if (players < sample.MinPlayers() || players > sample.MaxPlayers())
            players = sample.MinPlayers();
        int chips = OZG_VerbOps.Arg(args, "chips", "1000").ToInt();
        int seed = OZG_VerbOps.Arg(args, "seed", "1").ToInt();
        // Per hundred: how many moves are picked by chance rather than by
        // the game's bot.
        int wild = OZG_VerbOps.Arg(args, "wild", "40").ToInt();
        // How often a save is loaded back, in moves: a long game's every load
        // plays it all again.
        int every = OZG_VerbOps.Arg(args, "reload", "7").ToInt();
        if (every < 1)
            every = 7;
        // Per mille of moves: a hand opened or closed by chance before the move
        // (the show-hand design), and after the deal's end a few more.
        int showRate = OZG_VerbOps.Arg(args, "show", "0").ToInt();
        OZG_ShowFuzz.Reset();
        // Per mille of moves: a sleight's change by chance (card sharp's design
        // §6.7; the later games since 2026-11-30), any kind, a game refusing
        // the kinds it does not take; picks=1: the dealer chooses two cards of
        // every deal, and hold'em must deal them to him.
        int sleightRate = OZG_VerbOps.Arg(args, "sleights", "0").ToInt();
        bool picks = OZG_VerbOps.Arg(args, "picks", "0") == "1";
        // Per mille of moves: a player stands up discarding his cards
        // (DropSeat, as the session does), or walks away and comes back (the
        // moves he may skip are skipped for him: SkipAbsent, as the session's
        // Settle does). The owner's ask, 2026-12-01: what does standing up do
        // in every game? A seat that stood up is never waited for again.
        int dropRate = OZG_VerbOps.Arg(args, "drop", "0").ToInt();
        int awayRate = OZG_VerbOps.Arg(args, "away", "0").ToInt();
        int drops = 0;
        int skips = 0;
        // twins=<n>: the deck of every deal holds n cards more, copies of faces
        // of the game's set by chance (the owner's ask, 2026-11-30: do the card
        // games bear a deck with cards alike?).
        int twins = OZG_VerbOps.Arg(args, "twins", "0").ToInt();
        s_Sleights = 0;
        s_SleightsRefused = 0;
        s_Picks = 0;
        map<string, string> options = new map<string, string>();
        OZG_VerbOps.Pairs(OZG_VerbOps.Arg(args, "opt", ""), options);

        OZG_Random chance;
        if (seed == 0)
            chance = new OZG_Random();
        else
            chance = new OZG_BenchSeeded(seed);

        array<int> seats = new array<int>();
        array<int> stacks = new array<int>();
        int i;
        for (i = 0; i < players; i++)
        {
            seats.Insert(i);
            stacks.Insert(chips);
        }

        int started = TickCount(0);
        int moves = 0;
        int longest = 0;
        int ended = 0;
        int rebuys = 0;
        int closed = 0;
        string hint = "";
        string last = "";
        // The dealers by the rules: the seats that dealt, and how many times
        // the deal passed to another seat.
        array<int> dealersSeen = new array<int>();
        int dealerTurns = 0;
        int lastDealer = -1;
        for (int d = 0; d < deals; d++)
        {
            OZG_Game game = OZG_Games.Create(id);
            array<int> dealt = new array<int>();
            array<int> amounts = new array<int>();
            for (i = 0; i < seats.Count(); i++)
            {
                // A seat with no chips gets a rebuy, as a host would give.
                if (game.UsesStakes() && stacks[i] <= 0)
                {
                    stacks[i] = chips;
                    rebuys++;
                }
                dealt.Insert(seats[i]);
                amounts.Insert(stacks[i]);
            }
            int total = 0;
            for (i = 0; i < amounts.Count(); i++)
                total = total + amounts[i];
            if (game.UsesStakes())
                game.TakeStacks(dealt, amounts);
            if (twins > 0 && game.SetKind() == OZG_Const.SET_CARDS)
            {
                array<ref OZG_DealCard> deckCards = new array<ref OZG_DealCard>();
                WithTwins(game, twins, chance, deckCards);
                game.TakeCards(deckCards);
            }
            string fullHint = OZG_Const.HINT_HOST + "=0";
            if (hint != "")
                fullHint = hint + ";" + fullHint;
            // Who deals by the rules (the owner's word, 2026-11-30): the
            // session asks this before the deal; the deal must agree.
            int dealer = game.DealerSeat(dealt, fullHint);
            int choosing = dealer;
            if (choosing < 0)
                choosing = dealt[0];
            array<string> chosen = new array<string>();
            if (picks && game.SleightKind(OZG_Const.SLEIGHT_PICK))
            {
                array<string> setOf = new array<string>();
                game.CardsUsed(setOf);
                while (chosen.Count() < 2 && setOf.Count() > 0)
                {
                    int pickAt = chance.Below(setOf.Count());
                    chosen.Insert(setOf[pickAt]);
                    setOf.Remove(pickAt);
                }
                game.DealFirst(choosing, chosen);
            }
            string refusal;
            if (!game.Begin(dealt, options, chance, fullHint, refusal))
            {
                detail = "gfuzz " + id + ": DEFECT deal " + d.ToString() + " refused: " + refusal + " hint " + fullHint;
                return true;
            }
            string defect = Check(game, dealt, total);
            int dealtBy = game.DealtBy();
            if (defect == "" && dealer != dealtBy)
            {
                string named = dealer.ToString();
                string byWhom = dealtBy.ToString();
                defect = "the dealer by the rules was seat " + named;
                defect = defect + ", the deal was dealt by seat " + byWhom;
            }
            if (dealer >= 0 && dealersSeen.Find(dealer) < 0)
                dealersSeen.Insert(dealer);
            if (dealer >= 0 && dealer != lastDealer)
                dealerTurns++;
            lastDealer = dealer;
            // Hold'em deals the dealer's choice into his own two at once.
            if (defect == "" && chosen.Count() > 0 && id == OZG_PokerConst.GAME_ID)
                defect = PicksHeld(game, choosing, chosen);
            if (defect != "")
            {
                detail = "gfuzz " + id + ": DEFECT deal " + d.ToString() + " after the deal: " + defect;
                return true;
            }
            int steps = 0;
            array<int> gone = new array<int>();
            array<int> absent = new array<int>();
            while (!game.IsOver())
            {
                if (steps >= MOVE_LIMIT)
                {
                    detail = "gfuzz " + id + ": DEFECT deal " + d.ToString() + " never ends: " + game.Brief();
                    return true;
                }
                int actor = -1;
                for (i = 0; i < dealt.Count(); i++)
                {
                    if (game.Waits(dealt[i]))
                    {
                        actor = dealt[i];
                        break;
                    }
                }
                if (actor < 0)
                {
                    detail = "gfuzz " + id + ": DEFECT deal " + d.ToString() + " waits for nobody: " + game.Brief();
                    return true;
                }
                // A seat whose player stood up is free at a table: a game
                // that waits for it waits for ever.
                if (gone.Find(actor) >= 0)
                {
                    detail = "gfuzz " + id + ": DEFECT deal " + d.ToString() + " seat " + actor.ToString() + " stood up and is waited for: " + game.Brief();
                    return true;
                }
                if (dropRate > 0 && gone.Count() < dealt.Count() - 1 && chance.Below(1000) < dropRate)
                {
                    int leaver = dealt[chance.Below(dealt.Count())];
                    if (gone.Find(leaver) < 0)
                    {
                        game.DropSeat(leaver);
                        gone.Insert(leaver);
                        drops++;
                        defect = Check(game, dealt, total);
                        if (defect != "")
                        {
                            detail = "gfuzz " + id + ": DEFECT deal " + d.ToString() + " after seat " + leaver.ToString() + " stood up: " + defect;
                            return true;
                        }
                        // The deal may be over now, or the turn moved on.
                        continue;
                    }
                }
                if (awayRate > 0 && chance.Below(1000) < awayRate)
                {
                    absent.Clear();
                    int away = chance.Below(dealt.Count() + 1);
                    if (away < dealt.Count() && gone.Find(dealt[away]) < 0)
                        absent.Insert(dealt[away]);
                }
                array<string> can = new array<string>();
                game.Moves(actor, can);
                if (can.Count() == 0)
                {
                    detail = "gfuzz " + id + ": DEFECT deal " + d.ToString() + " seat " + actor.ToString() + " is waited for with no move: " + game.Brief();
                    return true;
                }
                if (sleightRate > 0 && chance.Below(1000) < sleightRate)
                {
                    defect = SleightOne(game, dealt, chance);
                    if (defect == "")
                        defect = Check(game, dealt, total);
                    if (defect != "")
                    {
                        detail = "gfuzz " + id + ": DEFECT deal " + d.ToString() + " after a sleight: " + defect;
                        return true;
                    }
                    // A sleight may end the deal or move the turn (ochko's
                    // hand gone over twenty-one): the loop looks again.
                    continue;
                }
                if (showRate > 0 && chance.Below(1000) < showRate)
                {
                    defect = OZG_ShowFuzz.ShowOne(game, dealt, chance);
                    if (defect == "")
                        defect = Check(game, dealt, total);
                    if (defect != "")
                    {
                        detail = "gfuzz " + id + ": DEFECT deal " + d.ToString() + " after a hand shown: " + defect;
                        return true;
                    }
                }
                string move;
                if (chance.Below(100) < wild)
                    move = can[chance.Below(can.Count())];
                else
                    move = game.BotMove(actor, chance);
                if (move == "")
                    move = can[0];
                if (!game.Act(actor, move, refusal))
                {
                    detail = "gfuzz " + id + ": DEFECT deal " + d.ToString() + " seat " + actor.ToString() + " move " + move + " offered and refused (" + refusal + "): " + game.Brief();
                    return true;
                }
                last = move;
                steps++;
                moves++;
                defect = Check(game, dealt, total);
                if (defect != "")
                {
                    detail = "gfuzz " + id + ": DEFECT deal " + d.ToString() + " after " + actor.ToString() + " " + move + ": " + defect;
                    return true;
                }
                if (absent.Count() > 0 && !game.IsOver())
                {
                    skips = skips + game.SkipAbsent(absent);
                    defect = Check(game, dealt, total);
                    if (defect != "")
                    {
                        detail = "gfuzz " + id + ": DEFECT deal " + d.ToString() + " after the absent seat's moves were skipped: " + defect;
                        return true;
                    }
                }
                if (steps % every == 0)
                {
                    defect = Reload(id, game);
                    if (defect != "")
                    {
                        detail = "gfuzz " + id + ": DEFECT deal " + d.ToString() + " reload: " + defect;
                        return true;
                    }
                }
            }
            // A hand may be shown after the deal's end too, until the next deal.
            for (int after = 0; showRate > 0 && after < 3; after++)
            {
                defect = OZG_ShowFuzz.ShowOne(game, dealt, chance);
                if (defect == "")
                    defect = Check(game, dealt, total);
                if (defect == "")
                    defect = Reload(id, game);
                if (defect != "")
                {
                    detail = "gfuzz " + id + ": DEFECT deal " + d.ToString() + " a hand shown after the end: " + defect;
                    return true;
                }
            }
            ended++;
            if (steps > longest)
                longest = steps;
            if (game.UsesStakes())
            {
                for (i = 0; i < dealt.Count(); i++)
                    stacks[i] = game.StackOf(dealt[i]);
            }
            hint = game.Outcome();
            // Preferans: a pool closed starts the next deal on a new sheet.
            if (id == OZG_PrefConst.GAME_ID && hint.IndexOf(";p=") < 0)
                closed++;
        }
        int ms = TickCount(started) / 10000;
        detail = "gfuzz " + id + ": " + ended.ToString() + " deals of " + players.ToString();
        detail = detail + ", " + moves.ToString() + " moves, longest " + longest.ToString();
        if (sample.UsesStakes())
            detail = detail + ", rebuys " + rebuys.ToString();
        if (dropRate > 0 || awayRate > 0)
            detail = detail + ", stood up " + drops.ToString() + ", skipped for the absent " + skips.ToString();
        if (id == OZG_PrefConst.GAME_ID)
            detail = detail + ", pools closed " + closed.ToString();
        if (showRate > 0)
            detail = detail + OZG_ShowFuzz.Said();
        if (twins > 0)
            detail = detail + ", a deck of " + twins.ToString() + " cards more, copies";
        if (sleightRate > 0)
            detail = detail + ", sleights " + s_Sleights.ToString() + " (refused " + s_SleightsRefused.ToString() + ")";
        if (s_Picks > 0)
            detail = detail + ", dealer's picks held " + s_Picks.ToString();
        if (dealersSeen.Count() > 0)
        {
            int dealerKinds = dealersSeen.Count();
            string kindsText = dealerKinds.ToString();
            string turnsText = dealerTurns.ToString();
            detail = detail + ", dealt by " + kindsText + " seats";
            detail = detail + " (the deal passed " + turnsText + " times)";
        }
        detail = detail + ", 0 defects, " + ms.ToString() + " ms; last hint " + hint;
        return true;
    }

    protected static int s_Sleights;
    protected static int s_SleightsRefused;
    protected static int s_Picks;

    // The game's set of cards and `twins` more: copies of faces of the set by
    // chance, each named as a deal names a second card of a face
    // (OZG_Cards.CopyNamed: "5c.1"), its look by chance -- what a deck holds
    // when a card of another deck was put into it.
    static void WithTwins(OZG_Game game, int twins, OZG_Random chance, array<ref OZG_DealCard> into)
    {
        into.Clear();
        // Not "set": a local named after a template type does not compile.
        array<string> ofGame = new array<string>();
        game.CardsUsed(ofGame);
        int i;
        for (i = 0; i < ofGame.Count(); i++)
            into.Insert(OZG_DealCard.Make(ofGame[i], 0));
        if (ofGame.Count() == 0)
            return;
        map<string, int> copies = new map<string, int>();
        for (i = 0; i < twins; i++)
        {
            int at = chance.Below(ofGame.Count());
            string face = ofGame[at];
            int made = 0;
            copies.Find(face, made);
            made++;
            copies.Set(face, made);
            string twinName = OZG_Cards.CopyNamed(face, made);
            into.Insert(OZG_DealCard.Make(twinName, chance.Below(2)));
        }
    }

    // One sleight's change, a seat, a kind and a card by chance: slip, a card
    // out, swap or throw. A refusal is counted, not a defect -- unless the game
    // took a kind it says it does not take.
    protected static string SleightOne(OZG_Game game, array<int> seats, OZG_Random chance)
    {
        int seat = seats[chance.Below(seats.Count())];
        int kind = chance.Below(4);
        array<string> faces = new array<string>();
        OZG_Cards.Whole(faces);
        string face = faces[chance.Below(faces.Count())];
        string name = game.SleightName(face);
        int look = chance.Below(2);
        OZG_DealCard rec = OZG_DealCard.Make(name, look);
        OZG_GPrivate own = new OZG_GPrivate();
        string err;
        JsonFileLoader<OZG_GPrivate>.LoadData(game.SeatView(seat), own, err);
        string card = "";
        if (own.Held && own.Held.Count() > 0)
            card = own.Held[chance.Below(own.Held.Count())];
        string refusal;
        bool done = false;
        string what = OZG_Const.SLEIGHT_SLIP;
        if (kind == 0)
        {
            done = game.SleightIn(seat, rec, refusal);
        }
        else if (kind == 1)
        {
            done = game.SleightOut(seat, card, refusal);
        }
        else if (kind == 2)
        {
            what = OZG_Const.SLEIGHT_SWAP;
            done = game.SleightSwap(seat, card, rec, refusal);
        }
        else
        {
            what = OZG_Const.SLEIGHT_THROW;
            done = game.SleightDiscard(seat, card, refusal);
        }
        if (!done)
        {
            s_SleightsRefused++;
            return "";
        }
        if (!game.SleightKind(what))
            return "the game took a " + what + " it does not take (seat " + seat.ToString() + ")";
        s_Sleights++;
        return "";
    }

    // The dealer's chosen cards lie in his hand.
    protected static string PicksHeld(OZG_Game game, int dealer, array<string> chosen)
    {
        OZG_GPrivate own = new OZG_GPrivate();
        string err;
        if (!JsonFileLoader<OZG_GPrivate>.LoadData(game.SeatView(dealer), own, err) || !own.Held)
            return "the dealer's view does not read";
        for (int i = 0; i < chosen.Count(); i++)
        {
            if (own.Held.Find(chosen[i]) < 0)
                return "the dealer chose " + chosen[i] + " and holds " + OZG_Text.JoinIds(own.Held);
        }
        s_Picks = s_Picks + chosen.Count();
        return "";
    }

    // What is wrong with a game now, or "".
    protected static string Check(OZG_Game game, array<int> dealt, int total)
    {
        string why;
        if (!game.Sound(why))
            return "unsound: " + why + " | " + game.Brief();
        if (game.UsesStakes())
        {
            int sum = 0;
            for (int i = 0; i < dealt.Count(); i++)
            {
                int s = game.StackOf(dealt[i]);
                if (s < 0)
                    return "seat " + dealt[i].ToString() + " has no stack | " + game.Brief();
                sum = sum + s;
            }
            if (sum != total)
                return "chips " + sum.ToString() + " of " + total.ToString() + " | " + game.Brief();
        }
        string pub = game.PublicView();
        if (pub == "" || pub == "{}")
            return "no public view";
        OZG_GPublic gp = new OZG_GPublic();
        string err;
        if (!JsonFileLoader<OZG_GPublic>.LoadData(pub, gp, err))
            return "the public view does not read: " + err;
        for (int k = 0; k < dealt.Count(); k++)
        {
            string own = game.SeatView(dealt[k]);
            OZG_GPrivate gv = new OZG_GPrivate();
            if (!JsonFileLoader<OZG_GPrivate>.LoadData(own, gv, err))
                return "the view of seat " + dealt[k].ToString() + " does not read: " + err;
        }
        // Every hand of cards as the game says it lies (show-hand design); a
        // board's or dice's view has no hand to lay open.
        if (game.SetKind() != OZG_Const.SET_CARDS)
            return "";
        return OZG_ShowFuzz.CheckGeneric(game, dealt);
    }

    // hold'em's hands on known cases: each line "cards > cards" or "cards =
    // cards" must hold, and each "cards : kind" must score that kind.
    //   oz_games {"op":"phands"}
    static bool PokerHands(map<string, string> args, out string detail)
    {
        array<string> cases = {
            "As Ks Qs Js Ts : 8",
            "5d 4d 3d 2d Ad : 8",
            "9c 9d 9h 9s 2c : 7",
            "Kc Kd Kh 2s 2c : 6",
            "2h 7h 9h Jh Kh : 5",
            "As 2d 3c 4h 5s : 4",
            "Tc Jd Qh Ks As : 4",
            "7c 7d 7h 2s 9c : 3",
            "7c 7d 2h 2s 9c : 2",
            "7c 7d 3h 2s 9c : 1",
            "Ac Jd 9h 4s 2c : 0",
            "As 2d 3c 4h 5s < 2s 3d 4c 5h 6s",
            "Kc Kd Kh 2s 2c > 2h 7h 9h Jh Kh",
            "Ac Ad 9h 4s 2c > Ac Ad 8h 4s 3c",
            "Ac Ad 9h 4s 2c = Ah As 9d 4c 2d",
            "Kc Kd 5h 5s 9c > Kh Ks 5d 5c 8c",
            "As Ks Qs Js Ts 2d 3c > 9h 9d 9c 9s Ah Kd Qc",
            "2c 2d 2h 3s 3c 4d 4h = 2c 2d 2h 4s 4c 3d 3h",
            "Ah Kh 2c 3d 4s 5h 9c > Ks Kd 2c 3d 4s 5h 9c"
        };
        int checked = 0;
        for (int i = 0; i < cases.Count(); i++)
        {
            string line = cases[i];
            string sign = ":";
            if (line.IndexOf(" > ") > 0)
                sign = ">";
            else if (line.IndexOf(" < ") > 0)
                sign = "<";
            else if (line.IndexOf(" = ") > 0)
                sign = "=";
            int at = line.IndexOf(" " + sign + " ");
            string leftText = line.Substring(0, at);
            string rightText = line.Substring(at + 3, line.Length() - at - 3);
            array<string> left = new array<string>();
            OZG_Cards.Parse(leftText, left);
            int a = OZG_Poker.BestScore(left);
            bool ok = false;
            if (sign == ":")
            {
                ok = OZG_Poker.KindOf(a) == rightText.ToInt();
            }
            else
            {
                array<string> right = new array<string>();
                OZG_Cards.Parse(rightText, right);
                int b = OZG_Poker.BestScore(right);
                if (sign == ">")
                    ok = a > b;
                if (sign == "<")
                    ok = a < b;
                if (sign == "=")
                    ok = a == b;
            }
            if (!ok)
            {
                detail = "phands: WRONG on '" + line + "' (" + a.ToString() + ", kind " + OZG_Poker.KindOf(a).ToString() + ")";
                return true;
            }
            checked++;
        }
        detail = "phands: " + checked.ToString() + " cases right";
        return true;
    }

    // bridge's score on known cases: "<level><strain> <doubled> <vul 0|1>
    // <made|down> <over or under> = <score>".
    //   oz_games {"op":"bscores"}
    static bool BridgeScores(map<string, string> args, out string detail)
    {
        array<string> cases = {
            "4H 0 0 made 0 = 420",
            "4H 0 1 made 0 = 620",
            "3N 0 0 made 0 = 400",
            "3N 0 1 made 0 = 600",
            "1N 0 0 made 1 = 120",
            "2S 1 0 made 0 = 470",
            "2S 0 0 made 2 = 170",
            "6C 2 0 made 0 = 1380",
            "7N 0 1 made 0 = 2220",
            "3D 1 1 made 1 = 870",
            "1C 0 0 made 0 = 70",
            "4S 1 1 down 1 = 200",
            "3N 1 0 down 3 = 500",
            "3N 1 0 down 4 = 800",
            "3N 1 1 down 3 = 800",
            "1N 2 0 down 1 = 200",
            "2H 0 1 down 2 = 200",
            "5D 0 0 down 3 = 150"
        };
        int checked = 0;
        for (int i = 0; i < cases.Count(); i++)
        {
            array<string> p = new array<string>();
            cases[i].Split(" ", p);
            int level = p[0].Substring(0, 1).ToInt();
            string strain = p[0].Substring(1, 1);
            int doubled = p[1].ToInt();
            bool vul = p[2] == "1";
            int n = p[4].ToInt();
            int want = p[6].ToInt();
            int got;
            if (p[3] == "made")
                got = OZG_Bridge.MadeScore(level, strain, doubled, vul, n);
            else
                got = OZG_Bridge.DownScore(n, doubled, vul);
            if (got != want)
            {
                detail = "bscores: WRONG on '" + cases[i] + "': " + got.ToString();
                return true;
            }
            checked++;
        }
        detail = "bscores: " + checked.ToString() + " cases right";
        return true;
    }

    // The game saved and loaded into a fresh one gives the same state back.
    protected static string Reload(string id, OZG_Game game)
    {
        string saved = game.SaveState();
        OZG_Game copy = OZG_Games.Create(id);
        if (!copy.LoadState(saved))
            return "the save does not load: " + game.Brief();
        if (copy.SaveState() != saved)
            return "the save loads into another state: " + game.Brief();
        return "";
    }
}
