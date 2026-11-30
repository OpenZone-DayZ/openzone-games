// What the dice games share (boards and dice design §6, §8): the seats in their
// order, whose dice each throws, every die as it fell, and the game kept as
// the moves and the dice: loading begins the game again and hands the dice
// out as they fell instead of throwing them.
class OZG_DiceGameConst
{
    static const string M_THROW = "throw";
    // A seat gone, kept among the moves so a loaded game has it too.
    static const string M_DROP = "~drop";
    static const string SHORT_DICE = "STR_OZG_DICE_SHORT";
}

class OZG_DiceGame extends OZG_Game
{
    protected ref array<int> m_Seats;
    protected ref OZG_DiceCups m_Cups;
    protected ref OZG_Random m_Chance;
    protected string m_Whose;
    protected string m_Opts;
    protected string m_Hint;
    // "<seat> <move>" as acted, and every die thrown, in order.
    protected ref array<string> m_Moves;
    protected ref array<int> m_Rolled;
    // While loading: the dice to hand out instead of throwing.
    protected ref array<int> m_Replay;
    // The stacks the game began with (a game for chips).
    protected ref array<int> m_StartSeats;
    protected ref array<int> m_StartChips;
    protected ref map<string, int> m_Have;
    protected bool m_Over;
    // Words: how it ended; and the lines said under them (the side pots,
    // DgSharePot).
    protected string m_End;
    protected ref array<string> m_EndMore;
    protected ref array<string> m_Hist;
    // The seats out of the game (left), by index; whose turn it is, and who
    // began.
    protected ref array<int> m_Gone;
    protected int m_Turn;
    protected int m_First;
    // The dice thrown since the session last asked (TakeThrows): the seat,
    // the die's place among its dice, the face.
    protected ref array<int> m_ThrewSeat;
    protected ref array<int> m_ThrewDie;
    protected ref array<int> m_ThrewFace;
    // The dice each seat threw last (by seat), for its plate (the canvas's "останній
    // кидок"): begun anew with a seat's first die of a move.
    protected ref map<int, ref array<int>> m_LastOf;
    // Beside m_LastOf: the place of each of those dice among the dice the seat throws.
    protected ref map<int, ref array<int>> m_LastAt;
    protected ref array<int> m_RolledThisMove;
    // The throws the game has seen (a seat's dice of one move are one throw) and the seat
    // that threw last: the windows play a throw when the number grows (OZG_GPublic.Throws).
    protected int m_ThrowNo;
    protected int m_ThrowSeat = -1;

    void OZG_DiceGame()
    {
        m_LastOf = new map<int, ref array<int>>();
        m_LastAt = new map<int, ref array<int>>();
        m_RolledThisMove = new array<int>();
        m_Seats = new array<int>();
        m_Cups = new OZG_DiceCups();
        m_Moves = new array<string>();
        m_Rolled = new array<int>();
        m_Replay = new array<int>();
        m_StartSeats = new array<int>();
        m_StartChips = new array<int>();
        m_Hist = new array<string>();
        m_EndMore = new array<string>();
        m_Gone = new array<int>();
        m_ThrewSeat = new array<int>();
        m_ThrewDie = new array<int>();
        m_ThrewFace = new array<int>();
        m_Whose = OZG_DiceConst.WHOSE_HOST;
    }

    override string SetKind()
    {
        return OZG_Const.SET_DICE;
    }

    override int MinPlayers()
    {
        return 2;
    }

    override int MaxPlayers()
    {
        return 6;
    }

    override int DiceNeeded()
    {
        return 5;
    }

    // Perudo is played with own dice only.
    protected bool OwnOnly()
    {
        return false;
    }

    override string DiceMode(map<string, string> options)
    {
        if (OwnOnly())
            return OZG_DiceConst.WHOSE_OWN;
        return super.DiceMode(options);
    }

    override void CardsUsed(array<string> into)
    {
        into.Clear();
        into.Insert(OZG_DiceConst.DIE_FACE);
    }

    override void TakePieces(array<string> faces)
    {
        m_Have = new map<string, int>();
        for (int i = 0; i < faces.Count(); i++)
        {
            int had = 0;
            m_Have.Find(faces[i], had);
            m_Have.Set(faces[i], had + 1);
        }
    }

    override void TakeDice(int seat, array<int> faces, array<int> weights)
    {
        m_Cups.Set(seat, faces, weights);
    }

    override void OptionList(array<ref OZG_Option> into)
    {
        into.Insert(OZG_DiceOptions.Whose(OwnOnly()));
        DgOptions(into);
    }

    override void TakeStacks(array<int> seats, array<int> amounts)
    {
        m_StartSeats.Copy(seats);
        m_StartChips.Copy(amounts);
    }

    // ---- what a kind of game gives -----------------------------------------------

    protected void DgOptions(array<ref OZG_Option> into)
    {
    }

    protected void DgRead(map<string, string> options)
    {
    }

    // The game set out: the seats are in m_Seats, the stacks in m_Start*.
    protected bool DgBegin(out string refusal)
    {
        refusal = "";
        return true;
    }

    // A move checked and made; false with a refusal.
    protected bool DgAct(int seat, string move, out string refusal)
    {
        refusal = OZG_Const.NO_MOVE;
        return false;
    }

    // ---- a game ------------------------------------------------------------------

    override bool Begin(array<int> seats, map<string, string> options, OZG_Random chance, string hint, out string refusal)
    {
        refusal = "";
        if (seats.Count() < MinPlayers() || seats.Count() > MaxPlayers())
        {
            refusal = OZG_Const.NO_PLAYERS;
            return false;
        }
        m_Chance = chance;
        m_Seats.Copy(seats);
        m_Hint = hint;
        m_Opts = OZG_BoardDuel.OptsText(options);
        string fallback = OZG_DiceConst.WHOSE_HOST;
        if (OwnOnly())
            fallback = OZG_DiceConst.WHOSE_OWN;
        m_Whose = OptionOf(options, OZG_DiceConst.OPT_WHOSE, fallback);
        if (OwnOnly())
            m_Whose = OZG_DiceConst.WHOSE_OWN;
        DgRead(options);
        // The host's dice: the can laid out must hold enough of them.
        if (m_Have && m_Whose != OZG_DiceConst.WHOSE_OWN)
        {
            int dice = 0;
            m_Have.Find(OZG_DiceConst.DIE_FACE, dice);
            if (dice < DiceNeeded())
            {
                refusal = OZG_DiceGameConst.SHORT_DICE;
                return false;
            }
        }
        m_Moves.Clear();
        m_Rolled.Clear();
        m_Hist.Clear();
        m_Gone.Clear();
        m_Over = false;
        m_End = "";
        m_EndMore.Clear();
        // The seat after the one that began the last game begins this one.
        m_First = 0;
        int was = HintInt(hint, "first", -1);
        int at = m_Seats.Find(was);
        if (at >= 0)
            m_First = (at + 1) % m_Seats.Count();
        m_Turn = m_First;
        return DgBegin(refusal);
    }

    protected OZG_Random Chance()
    {
        if (!m_Chance)
            m_Chance = new OZG_Random();
        return m_Chance;
    }

    // The die `index` of the dice `seat` throws: as it falls, or as it fell
    // when the game is loaded.
    protected int DgRoll(int seat, int index)
    {
        int v;
        if (m_Replay.Count() > 0)
        {
            v = m_Replay[0];
            m_Replay.RemoveOrdered(0);
        }
        else
        {
            v = m_Cups.Of(seat, DiceNeeded()).Throw(index, Chance());
            // the dice rattle (boards and dice design §15): heard once a throw
            HearSound(OZG_SoundIds.ROLL);
            m_ThrewSeat.Insert(seat);
            m_ThrewDie.Insert(index);
            m_ThrewFace.Insert(v);
        }
        m_Rolled.Insert(v);
        if (m_RolledThisMove.Find(seat) < 0)
        {
            m_RolledThisMove.Insert(seat);
            m_ThrowNo++;
            m_ThrowSeat = seat;
            array<int> fresh = new array<int>();
            m_LastOf.Set(seat, fresh);
            array<int> freshAt = new array<int>();
            m_LastAt.Set(seat, freshAt);
        }
        array<int> last;
        if (m_LastOf.Find(seat, last) && last)
            last.Insert(v);
        array<int> lastAt;
        if (m_LastAt.Find(seat, lastAt) && lastAt)
            lastAt.Insert(index);
        return v;
    }

    protected void DgRollInto(int seat, int n, array<int> into)
    {
        into.Clear();
        for (int i = 0; i < n; i++)
            into.Insert(DgRoll(seat, i));
    }

    // The dice of `slots` (their places among the seat's dice) thrown, in that
    // order: a game that throws again only the dice left on the table.
    protected void DgRollSlots(int seat, array<int> slots, array<int> into)
    {
        into.Clear();
        for (int i = 0; i < slots.Count(); i++)
            into.Insert(DgRoll(seat, slots[i]));
    }

    override bool Act(int seat, string move, out string refusal)
    {
        refusal = OZG_Const.NO_MOVE;
        if (m_Over || m_Seats.Find(seat) < 0)
            return false;
        m_RolledThisMove.Clear();
        if (!DgAct(seat, move, refusal))
            return false;
        m_Moves.Insert(seat.ToString() + " " + move);
        refusal = "";
        return true;
    }

    protected int DgIndex(int seat)
    {
        return m_Seats.Find(seat);
    }

    override bool IsOver()
    {
        return m_Over;
    }

    override void TakeThrows(array<int> seats, array<int> dice, array<int> faces)
    {
        for (int i = 0; i < m_ThrewSeat.Count(); i++)
        {
            seats.Insert(m_ThrewSeat[i]);
            dice.Insert(m_ThrewDie[i]);
            faces.Insert(m_ThrewFace[i]);
        }
        m_ThrewSeat.Clear();
        m_ThrewDie.Clear();
        m_ThrewFace.Clear();
    }

    // A throw is the seat's next move: its turn, and nothing else to do first.
    override bool ThrowsNext(int seat)
    {
        if (m_Over || seat != DgCurrent())
            return false;
        array<string> can = new array<string>();
        Moves(seat, can);
        return can.Find(OZG_DiceGameConst.M_THROW) >= 0;
    }

    override string Outcome()
    {
        if (m_Seats.Count() == 0)
            return "";
        return "first=" + m_Seats[m_First].ToString();
    }

    // The next index after `i` still in the game.
    protected int DgNextIndex(int i)
    {
        int n = m_Seats.Count();
        for (int k = 1; k <= n; k++)
        {
            int j = (i + k) % n;
            if (m_Gone.Find(j) < 0)
                return j;
        }
        return i;
    }

    protected int DgLeft()
    {
        return m_Seats.Count() - m_Gone.Count();
    }

    protected int DgCurrent()
    {
        if (m_Over || m_Turn < 0 || m_Turn >= m_Seats.Count())
            return -1;
        return m_Seats[m_Turn];
    }

    override bool Waits(int seat)
    {
        return !m_Over && seat == DgCurrent();
    }

    // A throw is never a move one may pass over (design §6.3): the table waits
    // for an absent player, or the host lets him go. So nothing is Skippable.

    // The turn passed on with nothing done (a seat gone); a kind ends what its
    // turn had going.
    protected void DgPassTurn()
    {
        m_Turn = DgNextIndex(m_Turn);
    }

    override void DropSeat(int seat)
    {
        int i = m_Seats.Find(seat);
        if (i < 0 || m_Gone.Find(i) >= 0 || m_Over)
            return;
        m_Moves.Insert(seat.ToString() + " " + OZG_DiceGameConst.M_DROP);
        bool current = i == m_Turn;
        m_Gone.Insert(i);
        DgGone(i);
        if (m_Over)
            return;
        if (DgLeft() <= 1)
        {
            int last = DgNextIndex(i);
            DgWonBy(last, "STR_OZG_DICE_END_LEFT");
            return;
        }
        if (current)
            DgPassTurn();
    }

    // A kind's own bookkeeping of a seat gone.
    protected void DgGone(int index)
    {
    }

    // The game won by the seat of index `i`.
    protected void DgWonBy(int i, string reasonKey)
    {
        DgFinish(OZG_Words.W2("STR_OZG_DICE_END_WON", OZG_Words.SeatArg(m_Seats[i]), OZG_Words.KeyArg(reasonKey)));
    }

    protected void DgFinish(string words)
    {
        m_Over = true;
        m_End = words;
        HearSound(OZG_SoundIds.OVER);
    }

    // The pot shared at the game's end (the owner, 2026-11-30: side pots in
    // the games with a pot too, and told). Level by level of what the seats
    // put in (`put`, by index), as hold'em shares its pots: a level goes to
    // the best `rank` of the seats that covered it and are still in the game
    // (`canWin` 1), shared on a tie, an odd chip to the first by index; a
    // level only its one payer covered is his chips back. Chips of seats gone
    // beyond every level go with the main pot. `chips` gets the shares. The
    // winner has the best rank, so the main pot is his. Returns the words of
    // the end: `endKey` (taker, chips) when one pot was played for or one
    // seat took them all, else the main pot's; `endTook` the chips those
    // words name. The side pots and a bet given back go to m_EndMore
    // (DgSayEndMore says them).
    protected string DgSharePot(array<int> put, array<int> rank, array<int> canWin, array<int> chips, string endKey, out int endTook)
    {
        endTook = 0;
        int n = put.Count();
        int i;
        array<int> left = new array<int>();
        left.Copy(put);
        array<int> potSize = new array<int>();
        array<int> potBack = new array<int>();
        array<int> takePot = new array<int>();
        array<int> takeSeat = new array<int>();
        array<int> takeChips = new array<int>();
        int guard = 0;
        while (guard < 32)
        {
            guard++;
            int level = -1;
            for (i = 0; i < n; i++)
            {
                if (canWin[i] == 1 && left[i] > 0)
                {
                    if (level < 0 || left[i] < level)
                        level = left[i];
                }
            }
            if (level < 0)
                break;
            int pot = 0;
            int payers = 0;
            array<int> eligible = new array<int>();
            for (i = 0; i < n; i++)
            {
                int take = left[i];
                if (take > level)
                    take = level;
                if (take <= 0)
                    continue;
                pot = pot + take;
                payers++;
                left[i] = left[i] - take;
                if (canWin[i] == 1 && take == level)
                    eligible.Insert(i);
            }
            int back = 0;
            if (payers == 1 && eligible.Count() == 1)
                back = 1;
            int potNo = potSize.Count();
            potSize.Insert(pot);
            potBack.Insert(back);
            DgShareOne(pot, eligible, rank, chips, potNo, takePot, takeSeat, takeChips);
        }
        int spill = 0;
        for (i = 0; i < n; i++)
        {
            spill = spill + left[i];
            left[i] = 0;
        }
        if (spill > 0)
        {
            array<int> all = new array<int>();
            for (i = 0; i < n; i++)
            {
                if (canWin[i] == 1)
                    all.Insert(i);
            }
            if (potSize.Count() == 0)
            {
                potSize.Insert(0);
                potBack.Insert(0);
            }
            potSize[0] = potSize[0] + spill;
            DgShareOne(spill, all, rank, chips, 0, takePot, takeSeat, takeChips);
        }

        int played = 0;
        int p;
        for (p = 0; p < potSize.Count(); p++)
        {
            if (potBack[p] == 0 && potSize[p] > 0)
                played++;
        }
        // Who took the pots played for: one seat took them all, or more.
        int k;
        int onlyTaker = -1;
        bool oneTaker = true;
        int sum = 0;
        for (k = 0; k < takePot.Count(); k++)
        {
            int ofPot = takePot[k];
            if (potBack[ofPot] == 1)
                continue;
            if (onlyTaker < 0)
                onlyTaker = takeSeat[k];
            else if (takeSeat[k] != onlyTaker)
                oneTaker = false;
            sum = sum + takeChips[k];
        }
        string endWords = "";
        if (onlyTaker >= 0 && oneTaker)
        {
            // The words as ever: one seat took what was played for.
            int onlySeat = m_Seats[onlyTaker];
            string onlyWho = OZG_Words.SeatArg(onlySeat);
            string onlySum = sum.ToString();
            endWords = OZG_Words.W2(endKey, onlyWho, onlySum);
            endTook = sum;
        }
        else
        {
            int sides = played - 1;
            int side = 0;
            for (p = 0; p < potSize.Count(); p++)
            {
                if (potBack[p] == 1 || potSize[p] <= 0)
                    continue;
                int takers = 0;
                for (k = 0; k < takePot.Count(); k++)
                {
                    if (takePot[k] == p)
                        takers++;
                }
                string key = endKey;
                string number = "";
                if (played > 1)
                    key = "STR_OZG_DICE_TOOK_MAIN";
                if (p > 0)
                {
                    side++;
                    key = "STR_OZG_DICE_TOOK_SIDE";
                    if (takers > 1)
                        key = "STR_OZG_DICE_SHARE_SIDE";
                    if (sides > 1)
                    {
                        key = key + "_N";
                        number = side.ToString();
                    }
                }
                for (k = 0; k < takePot.Count(); k++)
                {
                    if (takePot[k] != p)
                        continue;
                    int seatNo = m_Seats[takeSeat[k]];
                    string taker = OZG_Words.SeatArg(seatNo);
                    string amount = takeChips[k].ToString();
                    string line;
                    if (number == "")
                        line = OZG_Words.W2(key, taker, amount);
                    else
                        line = OZG_Words.W3(key, taker, amount, number);
                    if (endWords == "")
                    {
                        endWords = line;
                        endTook = takeChips[k];
                    }
                    else
                    {
                        m_EndMore.Insert(line);
                    }
                }
            }
        }
        for (k = 0; k < takePot.Count(); k++)
        {
            int backNo = takePot[k];
            if (potBack[backNo] != 1)
                continue;
            int backSeat = m_Seats[takeSeat[k]];
            string backWho = OZG_Words.SeatArg(backSeat);
            string backAmount = takeChips[k].ToString();
            m_EndMore.Insert(OZG_Words.W2("STR_OZG_DICE_BACK", backWho, backAmount));
        }
        return endWords;
    }

    // The lines under the end's words said, after the game's own line.
    protected void DgSayEndMore()
    {
        for (int k = 0; k < m_EndMore.Count(); k++)
            Say(m_EndMore[k]);
    }

    // One level to the best rank of `eligible`, shared on a tie (an odd chip
    // to the first by index); what each took kept under the level's number,
    // a seat's takes of one level added up.
    protected void DgShareOne(int pot, array<int> eligible, array<int> rank, array<int> chips, int potNo, array<int> takePot, array<int> takeSeat, array<int> takeChips)
    {
        if (pot <= 0 || eligible.Count() == 0)
            return;
        int i;
        int first = eligible[0];
        int top = rank[first];
        for (i = 1; i < eligible.Count(); i++)
        {
            int one = eligible[i];
            if (rank[one] > top)
                top = rank[one];
        }
        array<int> winners = new array<int>();
        for (i = 0; i < eligible.Count(); i++)
        {
            int at = eligible[i];
            if (rank[at] == top)
                winners.Insert(at);
        }
        int part = pot / winners.Count();
        int odd = pot - part * winners.Count();
        for (i = 0; i < winners.Count(); i++)
        {
            int give = part;
            if (i < odd)
                give = give + 1;
            int who = winners[i];
            chips[who] = chips[who] + give;
            int found = -1;
            for (int j = 0; j < takePot.Count(); j++)
            {
                if (takePot[j] == potNo && takeSeat[j] == who)
                {
                    found = j;
                    break;
                }
            }
            if (found >= 0)
            {
                takeChips[found] = takeChips[found] + give;
                continue;
            }
            takePot.Insert(potNo);
            takeSeat.Insert(who);
            takeChips.Insert(give);
        }
    }

    // ---- kept and loaded -----------------------------------------------------------

    static string Dash(string s)
    {
        if (s == "")
            return "-";
        return s;
    }

    static string Undash(string s)
    {
        if (s == "-")
            return "";
        return s;
    }

    static string Ints(array<int> values, string sep)
    {
        string s = "";
        for (int i = 0; i < values.Count(); i++)
        {
            if (i > 0)
                s = s + sep;
            s = s + values[i].ToString();
        }
        return s;
    }

    static void IntsOf(string text, string sep, array<int> into)
    {
        into.Clear();
        array<string> parts = new array<string>();
        OZG_Text.SplitLong(text, sep, parts);
        for (int i = 0; i < parts.Count(); i++)
        {
            if (parts[i] != "")
                into.Insert(parts[i].ToInt());
        }
    }

    override string SaveState()
    {
        string s = "g1;" + Dash(m_Opts);
        s = s + ";" + Dash(Ints(m_Seats, ","));
        // The hint's pairs are joined with ';', the save's fields too.
        string hint = m_Hint;
        hint.Replace(";", "&");
        s = s + ";" + Dash(hint);
        s = s + ";" + Dash(Ints(m_StartSeats, ","));
        s = s + ";" + Dash(Ints(m_StartChips, ","));
        s = s + ";" + Dash(Ints(m_Rolled, " "));
        string moves = "";
        for (int i = 0; i < m_Moves.Count(); i++)
        {
            if (i > 0)
                moves = moves + "|";
            moves = moves + m_Moves[i];
        }
        s = s + ";" + Dash(moves);
        return s;
    }

    override bool LoadState(string data)
    {
        OZG_DiceGame again = OZG_DiceGame.Cast(Fresh());
        if (!again || !again.DgReplay(data))
            return false;
        // It loads: the same once more on this game -- heard by nobody (its end was
        // heard when it came).
        m_Have = null;
        bool loaded = DgReplay(data);
        array<int> unheard = new array<int>();
        TakeHeard(unheard);
        // and said by nobody: its lines are in the log already
        array<string> unsaid = new array<string>();
        TakeSaid(unsaid);
        return loaded;
    }

    // The game begun again and played again from the text.
    protected bool DgReplay(string data)
    {
        array<string> parts = new array<string>();
        OZG_Text.SplitLong(data, ";", parts);
        if (parts.Count() < 8 || parts[0] != "g1")
            return false;
        map<string, string> options = OZG_BoardDuel.OptsOf(Undash(parts[1]));
        array<int> seats = new array<int>();
        IntsOf(Undash(parts[2]), ",", seats);
        string hint = Undash(parts[3]);
        hint.Replace("&", ";");
        array<int> stackSeats = new array<int>();
        array<int> stackChips = new array<int>();
        IntsOf(Undash(parts[4]), ",", stackSeats);
        IntsOf(Undash(parts[5]), ",", stackChips);
        if (stackSeats.Count() > 0)
            TakeStacks(stackSeats, stackChips);
        // The dice and the moves can each pass 8191 bytes: read in place.
        m_Replay.Clear();
        array<string> rolled = new array<string>();
        OZG_Text.FieldPieces(data, ";", 6, " ", rolled);
        for (int r = 0; r < rolled.Count(); r++)
        {
            if (rolled[r] != "")
                m_Replay.Insert(rolled[r].ToInt());
        }
        string refusal;
        if (!Begin(seats, options, m_Chance, hint, refusal))
        {
            OZG_Log.Warn(GameId() + " load: the game does not begin again: " + refusal);
            return false;
        }
        array<string> moves = new array<string>();
        OZG_Text.FieldPieces(data, ";", 7, "|", moves);
        for (int i = 0; i < moves.Count(); i++)
        {
            string line = moves[i];
            if (line == "")
                continue;
            int space = line.IndexOf(" ");
            if (space <= 0)
            {
                OZG_Log.Warn(GameId() + " load: move " + i.ToString() + " has no seat: " + line);
                return false;
            }
            int seat = line.Substring(0, space).ToInt();
            string move = line.Substring(space + 1, line.Length() - space - 1);
            if (move == OZG_DiceGameConst.M_DROP)
            {
                DropSeat(seat);
                continue;
            }
            if (!Act(seat, move, refusal))
            {
                OZG_Log.Warn(GameId() + " load: move " + i.ToString() + " (" + line + ") refused: " + refusal + "; " + Everything());
                return false;
            }
        }
        bool clean = m_Replay.Count() == 0;
        if (!clean)
            OZG_Log.Warn(GameId() + " load: " + m_Replay.Count().ToString() + " dice left over of " + moves.Count().ToString() + " moves");
        m_Replay.Clear();
        return clean;
    }

    override string Brief()
    {
        string s = GameId() + " seats=" + Ints(m_Seats, ",");
        s = s + " moves=" + m_Moves.Count().ToString();
        if (m_Over)
            s = s + " over " + m_End;
        return s;
    }

    override string Everything()
    {
        return Brief() + " rolled=" + Ints(m_Rolled, " ");
    }

    override string BotMove(int seat, OZG_Random chance)
    {
        array<string> can = new array<string>();
        Moves(seat, can);
        if (can.Count() == 0)
            return "";
        OZG_Random dice = chance;
        if (!dice)
            dice = new OZG_Random();
        return can[dice.Below(can.Count())];
    }

    // The common words of a throw for the log: the seat's name comes first.
    override void MoveWords(string move, array<string> into)
    {
        into.Clear();
        if (move == OZG_DiceGameConst.M_THROW)
        {
            into.Insert("STR_OZG_DICE_LOG_THROW");
            return;
        }
        into.Insert("STR_OZG_DICE_LOG_MOVE");
        into.Insert(move);
    }

    // The view's text, the throws' number and who threw last put into it.
    protected string DgPublicOut(OZG_GPublic v)
    {
        v.Throws = m_ThrowNo;
        v.ThrowSeat = m_ThrowSeat;
        if (v.Ended == 1)
            v.ResultMore.Copy(m_EndMore);
        return DgPublicText(v);
    }

    static string DgPublicText(OZG_GPublic v)
    {
        string text;
        string err;
        JsonFileLoader<OZG_GPublic>.MakeData(v, text, err, false);
        return text;
    }

    static string DgPrivateText(OZG_GPrivate v)
    {
        string text;
        string err;
        JsonFileLoader<OZG_GPrivate>.MakeData(v, text, err, false);
        return text;
    }

    // A seat's plate: its role words and line words, and the dice it threw last as
    // faces (not where the dice are hidden: DgShowsLast).
    protected OZG_GSeat DgPlate(int seat, string role, string line)
    {
        OZG_GSeat g = new OZG_GSeat();
        g.SeatNo = seat;
        g.Role = role;
        g.Line = line;
        array<int> last;
        if (DgShowsLast() && m_LastOf.Find(seat, last) && last)
        {
            array<int> lastAt;
            m_LastAt.Find(seat, lastAt);
            for (int i = 0; i < last.Count(); i++)
            {
                int face = last[i];
                g.Faces.Insert(face.ToString());
                if (lastAt && i < lastAt.Count())
                {
                    int at = lastAt[i];
                    g.FacePlaces.Insert(at);
                }
            }
        }
        return g;
    }

    // Does everybody see the dice a seat threw last (perudo's stay under the cups).
    protected bool DgShowsLast()
    {
        return true;
    }

    protected OZG_GZone DgZone(string id, string label, array<int> dice)
    {
        OZG_GZone zone = new OZG_GZone();
        zone.Id = id;
        zone.Label = label;
        zone.Line = OZG_Words.W1("STR_OZG_DICE_SHOWN", OZG_DiceText.Line(dice));
        return zone;
    }
}
