// Thousand (boards and dice design §6.1): five dice; 1 scores 10, 5 scores 5,
// three of a kind its face x 10 (three ones 100), four of a kind double three,
// five of a kind ten times three (five ones: 1000, the game), 1-2-3-4-5 125 and
// 2-3-4-5-6 250 (all five of one throw). Scoring dice are put aside and the rest
// thrown again, or the turn's points written down; a throw that scores nothing
// loses the turn's points (a bolt); five dice put aside are all thrown again.
// The first to 1000 wins. The host's house rules, all on by default: entry (the
// first points need 50 in one turn), pits (a total falls into 200-299 or 600-699
// with its points written down, and climbs out in one turn: a turn that does not
// reach 300 or 700 is lost), the barrel (from 880 a turn counts only when it reaches
// 1000; three that do not fall back 120), overtaking (the one overtaken loses 50),
// three bolts in a row lose 100. The log says every point written and every point
// lost with its number (the owner, 2026-12-24: points went missing without a word).
//
// Moves: "throw"; "set:<positions>" (1-based, of the dice of the last throw);
// "write".
class OZG_ThousandConst
{
    static const string GAME_ID = "thousand";
    static const string LABEL = "STR_OZG_GAME_THOUSAND";
    static const int GOAL = 1000;
    static const string M_SET = "set:";
    static const string M_WRITE = "write";
    static const string OPT_ENTRY = "entry";
    static const string OPT_PITS = "pits";
    static const string OPT_BARREL = "barrel";
    static const string OPT_OVERTAKE = "overtake";
    static const string OPT_BOLTS = "bolts";
    static const int ENTRY = 50;
    static const int BARREL = 880;
    static const int BARREL_TRIES = 3;
    static const int BARREL_FALL = 120;
    static const int OVERTAKE_LOSS = 50;
    static const int BOLTS = 3;
    static const int BOLTS_LOSS = 100;
    // What writing the turn's points down does now (ThWriteKind; the window's button and
    // hint say it): they are added to the total; they may not be written yet, the entry's
    // points are not reached; they are lost, the total stands in a pit they do not climb
    // out of; they are lost, short of the goal on the barrel.
    static const int WRITE_KEPT = 0;
    static const int WRITE_ENTRY = 1;
    static const int WRITE_PIT = 2;
    static const int WRITE_BARREL = 3;
}

class OZG_Thousand extends OZG_DiceGame
{
    protected ref array<int> m_Total;
    protected ref array<int> m_Bolts;
    protected ref array<int> m_BarrelTries;
    protected ref array<int> m_Entered;
    protected int m_TurnPoints;
    // Dice to throw next (5 at a turn's start), the last throw, and the phase:
    // 0 throw, 1 put aside, 2 throw the rest or write.
    protected int m_Left = 5;
    protected ref array<int> m_Throw;
    protected ref array<int> m_Aside;
    // Beside m_Aside: the place of each die put aside among the seat's five.
    protected ref array<int> m_AsideSlots;
    protected int m_Phase;
    // Which of the seat's five dice (their places among them) are thrown next,
    // and which fell in the last throw: the dice left on the table are the ones
    // thrown again, so a loaded die weighs on its own throws only.
    protected ref array<int> m_Slots;
    protected ref array<int> m_ThrowSlots;
    // The dice of the last throw that were not put aside: they lie on the felt as they
    // fell until they are thrown again (their faces, their places among the seat's five).
    protected ref array<int> m_Lie;
    protected ref array<int> m_LieSlots;
    protected int m_Entry = 50;
    protected bool m_Pits = true;
    protected bool m_Barrel = true;
    protected bool m_Overtake = true;
    protected bool m_BoltRule = true;

    void OZG_Thousand()
    {
        m_Total = new array<int>();
        m_Bolts = new array<int>();
        m_BarrelTries = new array<int>();
        m_Entered = new array<int>();
        m_Throw = new array<int>();
        m_Aside = new array<int>();
        m_AsideSlots = new array<int>();
        m_Slots = new array<int>();
        m_ThrowSlots = new array<int>();
        m_Lie = new array<int>();
        m_LieSlots = new array<int>();
    }

    override string GameId()
    {
        return OZG_ThousandConst.GAME_ID;
    }

    override string LabelKey()
    {
        return OZG_ThousandConst.LABEL;
    }

    override OZG_Game Fresh()
    {
        return new OZG_Thousand();
    }

    override protected void DgOptions(array<ref OZG_Option> into)
    {
        OZG_Option entry = new OZG_Option();
        entry.OptionId = OZG_ThousandConst.OPT_ENTRY;
        entry.LabelKey = "STR_OZG_THOUSAND_ENTRY";
        entry.ValueIds.Insert("50");
        entry.ValueKeys.Insert("STR_OZG_THOUSAND_ENTRY_50");
        entry.ValueIds.Insert("0");
        entry.ValueKeys.Insert("STR_OZG_DICE_RULE_OFF");
        entry.DefaultId = "50";
        into.Insert(entry);
        into.Insert(Rule(OZG_ThousandConst.OPT_PITS, "STR_OZG_THOUSAND_PITS"));
        into.Insert(Rule(OZG_ThousandConst.OPT_BARREL, "STR_OZG_THOUSAND_BARREL"));
        into.Insert(Rule(OZG_ThousandConst.OPT_OVERTAKE, "STR_OZG_THOUSAND_OVERTAKE"));
        into.Insert(Rule(OZG_ThousandConst.OPT_BOLTS, "STR_OZG_THOUSAND_BOLTS"));
    }

    protected OZG_Option Rule(string id, string labelKey)
    {
        OZG_Option o = new OZG_Option();
        o.OptionId = id;
        o.LabelKey = labelKey;
        o.ValueIds.Insert("on");
        o.ValueKeys.Insert("STR_OZG_DICE_RULE_ON");
        o.ValueIds.Insert("off");
        o.ValueKeys.Insert("STR_OZG_DICE_RULE_OFF");
        o.DefaultId = "on";
        return o;
    }

    override protected void DgRead(map<string, string> options)
    {
        m_Entry = OptionOf(options, OZG_ThousandConst.OPT_ENTRY, "50").ToInt();
        // A comparison goes into a local first, never straight into a field.
        bool pits = OptionOf(options, OZG_ThousandConst.OPT_PITS, "on") == "on";
        bool barrel = OptionOf(options, OZG_ThousandConst.OPT_BARREL, "on") == "on";
        bool overtake = OptionOf(options, OZG_ThousandConst.OPT_OVERTAKE, "on") == "on";
        bool bolts = OptionOf(options, OZG_ThousandConst.OPT_BOLTS, "on") == "on";
        m_Pits = pits;
        m_Barrel = barrel;
        m_Overtake = overtake;
        m_BoltRule = bolts;
    }

    override protected bool DgBegin(out string refusal)
    {
        refusal = "";
        m_Total.Clear();
        m_Bolts.Clear();
        m_BarrelTries.Clear();
        m_Entered.Clear();
        for (int i = 0; i < m_Seats.Count(); i++)
        {
            m_Total.Insert(0);
            m_Bolts.Insert(0);
            m_BarrelTries.Insert(0);
            m_Entered.Insert(0);
        }
        ThNewTurn();
        return true;
    }

    protected void ThNewTurn()
    {
        m_TurnPoints = 0;
        m_Left = 5;
        m_Throw.Clear();
        m_Aside.Clear();
        m_AsideSlots.Clear();
        m_Phase = 0;
        ThAllSlots();
        m_ThrowSlots.Clear();
        m_Lie.Clear();
        m_LieSlots.Clear();
    }

    protected void ThAllSlots()
    {
        m_Slots.Clear();
        for (int i = 0; i < 5; i++)
            m_Slots.Insert(i);
    }

    override protected void DgPassTurn()
    {
        ThNewTurn();
        m_Turn = DgNextIndex(m_Turn);
    }

    // The seat in turn throws the dice left on the table (all five at its turn's start and
    // once all five were put aside); any other seat throws all five when its turn comes.
    override void DiceThrownAt(int seat, array<int> into)
    {
        into.Clear();
        int i;
        if (!m_Over && seat == DgCurrent() && m_Slots.Count() > 0)
        {
            for (i = 0; i < m_Slots.Count(); i++)
            {
                int slot = m_Slots[i];
                into.Insert(slot);
            }
            return;
        }
        for (i = 0; i < 5; i++)
            into.Insert(i);
    }

    // The points of dice put aside together; -1 when one of them scores
    // nothing.
    static int ThPoints(array<int> dice)
    {
        int n = dice.Count();
        if (n == 0)
            return -1;
        int c[7];
        int f;
        for (f = 0; f < 7; f++)
            c[f] = 0;
        for (int i = 0; i < n; i++)
            c[dice[i]] = c[dice[i]] + 1;
        if (n == 5)
        {
            bool low = true;
            bool high = true;
            for (f = 1; f <= 5; f++)
            {
                if (c[f] != 1)
                    low = false;
                if (c[f + 1] != 1)
                    high = false;
            }
            if (low)
                return 125;
            if (high)
                return 250;
        }
        int points = 0;
        for (f = 1; f <= 6; f++)
        {
            int k = c[f];
            if (k == 0)
                continue;
            int three = f * 10;
            if (f == 1)
                three = 100;
            if (k == 3)
            {
                points = points + three;
                continue;
            }
            if (k == 4)
            {
                points = points + 2 * three;
                continue;
            }
            if (k == 5)
            {
                points = points + 10 * three;
                continue;
            }
            if (f == 1)
            {
                points = points + 10 * k;
                continue;
            }
            if (f == 5)
            {
                points = points + 5 * k;
                continue;
            }
            return -1;
        }
        return points;
    }

    // Every way to put aside scoring dice of the last throw, one a set of
    // values: "set:<positions>".
    protected void ThSets(array<string> into)
    {
        into.Clear();
        int n = m_Throw.Count();
        array<string> seen = new array<string>();
        int masks = 1 << n;
        for (int mask = 1; mask < masks; mask++)
        {
            array<int> values = new array<int>();
            string positions = "";
            for (int b = 0; b < n; b++)
            {
                if ((mask & (1 << b)) == 0)
                    continue;
                values.Insert(m_Throw[b]);
                if (positions != "")
                    positions = positions + ",";
                positions = positions + (b + 1).ToString();
            }
            if (ThPoints(values) <= 0)
                continue;
            values.Sort();
            string key = Ints(values, "");
            if (seen.Find(key) >= 0)
                continue;
            seen.Insert(key);
            into.Insert(OZG_ThousandConst.M_SET + positions);
        }
    }

    // The values a "set:" move puts aside; false when it names a die twice or
    // none of the throw.
    protected bool ThValues(string move, array<int> into)
    {
        into.Clear();
        string list = move.Substring(OZG_ThousandConst.M_SET.Length(), move.Length() - OZG_ThousandConst.M_SET.Length());
        array<int> positions = new array<int>();
        IntsOf(list, ",", positions);
        array<int> used = new array<int>();
        for (int i = 0; i < positions.Count(); i++)
        {
            int p = positions[i] - 1;
            if (p < 0 || p >= m_Throw.Count() || used.Find(p) >= 0)
                return false;
            used.Insert(p);
            into.Insert(m_Throw[p]);
        }
        return into.Count() > 0;
    }

    // The places in the last throw (from 0) a "set:" move names.
    protected void ThPositions(string move, array<int> into)
    {
        into.Clear();
        string list = move.Substring(OZG_ThousandConst.M_SET.Length(), move.Length() - OZG_ThousandConst.M_SET.Length());
        array<int> positions = new array<int>();
        IntsOf(list, ",", positions);
        for (int i = 0; i < positions.Count(); i++)
            into.Insert(positions[i] - 1);
    }

    protected bool OnBarrel(int i)
    {
        return m_Barrel && m_Total[i] >= OZG_ThousandConst.BARREL;
    }

    // The top of the pit a total stands in: 300 from 200 to 299, 700 from 600 to 699; 0
    // outside the pits.
    static int ThPitTop(int total)
    {
        if (total >= 200 && total < 300)
            return 300;
        if (total >= 600 && total < 700)
            return 700;
        return 0;
    }

    // The pit the seat `i` (by index) stands in, by its top; 0 for none, or with the
    // house rule off.
    protected int ThInPit(int i)
    {
        if (!m_Pits)
            return 0;
        return ThPitTop(m_Total[i]);
    }

    // What writing `points` down does for the seat `i` (by index), OZG_ThousandConst's
    // WRITE_...; and how many points the turn must make to count (0: any will do).
    protected int ThWriteKind(int i, int points, out int need)
    {
        need = 0;
        if (m_Entry > 0 && m_Entered[i] == 0)
        {
            need = m_Entry;
            if (points < need)
                return OZG_ThousandConst.WRITE_ENTRY;
            return OZG_ThousandConst.WRITE_KEPT;
        }
        if (OnBarrel(i))
        {
            need = OZG_ThousandConst.GOAL - m_Total[i];
            if (points < need)
                return OZG_ThousandConst.WRITE_BARREL;
            return OZG_ThousandConst.WRITE_KEPT;
        }
        int top = ThInPit(i);
        if (top > 0)
        {
            need = top - m_Total[i];
            if (points < need)
                return OZG_ThousandConst.WRITE_PIT;
        }
        return OZG_ThousandConst.WRITE_KEPT;
    }

    protected bool MayWrite()
    {
        if (m_Phase != 2)
            return false;
        int need;
        return ThWriteKind(m_Turn, m_TurnPoints, need) != OZG_ThousandConst.WRITE_ENTRY;
    }

    override protected bool DgAct(int seat, string move, out string refusal)
    {
        refusal = OZG_Const.NO_MOVE;
        if (seat != DgCurrent())
            return false;
        int i = m_Turn;
        if (move == OZG_DiceGameConst.M_THROW && (m_Phase == 0 || m_Phase == 2))
        {
            if (m_Slots.Count() == 0)
                ThAllSlots();
            // all five were put aside: they are picked up and thrown again, none lies
            // aside then (the turn's points stay)
            if (m_Slots.Count() >= 5)
            {
                m_Aside.Clear();
                m_AsideSlots.Clear();
            }
            m_Lie.Clear();
            m_LieSlots.Clear();
            DgRollSlots(seat, m_Slots, m_Throw);
            m_ThrowSlots.Copy(m_Slots);
            string throwWho = OZG_Words.SeatArg(seat);
            string throwDice = OZG_DiceText.Line(m_Throw);
            SayMove(OZG_Words.W2("STR_OZG_THOUSAND_SAID_THROW", throwWho, throwDice));
            array<string> sets = new array<string>();
            ThSets(sets);
            if (sets.Count() > 0)
            {
                m_Phase = 1;
                return true;
            }
            ThBolt(i);
            return true;
        }
        if (move.IndexOf(OZG_ThousandConst.M_SET) == 0 && m_Phase == 1)
        {
            array<int> values = new array<int>();
            if (!ThValues(move, values))
                return false;
            int points = ThPoints(values);
            if (points <= 0)
                return false;
            // each word a local first (dice poker's view says why)
            int turnNow = m_TurnPoints + points;
            string setWho = OZG_Words.SeatArg(seat);
            string setDice = OZG_DiceText.Line(values);
            string setPoints = points.ToString();
            string setTurn = turnNow.ToString();
            SayMove(OZG_Words.W4("STR_OZG_THOUSAND_SAID_SET", setWho, setDice, setPoints, setTurn));
            // Five ones: the game.
            if (points == 1000 && values.Count() == 5)
            {
                m_Total[i] = m_Total[i] + 1000;
                DgWonBy(i, "STR_OZG_THOUSAND_END_ONES");
                return true;
            }
            m_TurnPoints = m_TurnPoints + points;
            array<int> taken = new array<int>();
            ThPositions(move, taken);
            for (int k = 0; k < values.Count(); k++)
            {
                int value = values[k];
                m_Aside.Insert(value);
                // which of the seat's five it is: put aside in its own colour
                int asideSlot = -1;
                if (k < taken.Count())
                {
                    int pos = taken[k];
                    if (pos >= 0 && pos < m_ThrowSlots.Count())
                        asideSlot = m_ThrowSlots[pos];
                }
                m_AsideSlots.Insert(asideSlot);
            }
            // The dice left on the table are thrown next; all five put aside,
            // all five again.
            array<int> rest = new array<int>();
            m_Lie.Clear();
            m_LieSlots.Clear();
            for (int r = 0; r < m_ThrowSlots.Count(); r++)
            {
                if (taken.Find(r) >= 0)
                    continue;
                int restSlot = m_ThrowSlots[r];
                int restFace = m_Throw[r];
                rest.Insert(restSlot);
                m_Lie.Insert(restFace);
                m_LieSlots.Insert(restSlot);
            }
            m_Slots.Copy(rest);
            if (m_Slots.Count() == 0)
                ThAllSlots();
            m_Left = m_Slots.Count();
            m_Throw.Clear();
            m_ThrowSlots.Clear();
            m_Phase = 2;
            return true;
        }
        if (move == OZG_ThousandConst.M_WRITE && MayWrite())
        {
            ThWrite(i);
            return true;
        }
        return false;
    }

    // Points taken off a seat's total (by index), said with the number and what is left:
    // "%1 ... loses %2, %3 in all".
    protected void ThTakeOff(int i, int loss, string key)
    {
        int left = m_Total[i] - loss;
        m_Total[i] = left;
        string who = OZG_Words.SeatArg(m_Seats[i]);
        string lossText = loss.ToString();
        string leftText = left.ToString();
        Say(OZG_Words.W3(key, who, lossText, leftText));
        ThSayStands(i);
    }

    // Where a seat's total (by index) that changed asks for more in one turn, the log says
    // how much: on the barrel to win, in a pit to climb out.
    protected void ThSayStands(int i)
    {
        int need = 0;
        string key = "";
        if (OnBarrel(i))
        {
            key = "STR_OZG_THOUSAND_SAID_ON_BARREL";
            need = OZG_ThousandConst.GOAL - m_Total[i];
        }
        else if (ThInPit(i) > 0)
        {
            key = "STR_OZG_THOUSAND_SAID_IN_PIT";
            need = ThInPit(i) - m_Total[i];
        }
        if (key == "")
            return;
        string who = OZG_Words.SeatArg(m_Seats[i]);
        string needText = need.ToString();
        Say(OZG_Words.W2(key, who, needText));
    }

    // A throw that scored nothing: the turn's points lost.
    protected void ThBolt(int i)
    {
        m_Hist.Insert(m_Seats[i].ToString() + " bolt");
        string who = OZG_Words.SeatArg(m_Seats[i]);
        string lost = m_TurnPoints.ToString();
        if (m_TurnPoints > 0)
            Say(OZG_Words.W2("STR_OZG_THOUSAND_SAID_BOLT_LOST", who, lost));
        else
            Say(OZG_Words.W1("STR_OZG_THOUSAND_SAID_BOLT", who));
        if (m_BoltRule)
        {
            m_Bolts[i] = m_Bolts[i] + 1;
            if (m_Bolts[i] >= OZG_ThousandConst.BOLTS)
            {
                m_Bolts[i] = 0;
                ThTakeOff(i, OZG_ThousandConst.BOLTS_LOSS, "STR_OZG_THOUSAND_SAID_BOLTS");
            }
        }
        if (OnBarrel(i))
            ThBarrelMiss(i);
        DgPassTurn();
    }

    protected void ThBarrelMiss(int i)
    {
        m_BarrelTries[i] = m_BarrelTries[i] + 1;
        if (m_BarrelTries[i] < OZG_ThousandConst.BARREL_TRIES)
            return;
        m_BarrelTries[i] = 0;
        ThTakeOff(i, OZG_ThousandConst.BARREL_FALL, "STR_OZG_THOUSAND_SAID_FALL");
    }

    protected void ThWrite(int i)
    {
        int points = m_TurnPoints;
        int was = m_Total[i];
        int now = was + points;
        int need;
        int kind = ThWriteKind(i, points, need);
        string who = OZG_Words.SeatArg(m_Seats[i]);
        string pointsText = points.ToString();
        m_Bolts[i] = 0;
        if (kind == OZG_ThousandConst.WRITE_BARREL)
        {
            int tryNo = m_BarrelTries[i] + 1;
            string tryText = tryNo.ToString();
            SayMove(OZG_Words.W3("STR_OZG_THOUSAND_SAID_SHORT", who, pointsText, tryText));
            ThBarrelMiss(i);
            DgPassTurn();
            return;
        }
        if (kind == OZG_ThousandConst.WRITE_PIT)
        {
            string needText = need.ToString();
            m_Hist.Insert(m_Seats[i].ToString() + " pit");
            SayMove(OZG_Words.W3("STR_OZG_THOUSAND_SAID_PIT", who, pointsText, needText));
            DgPassTurn();
            return;
        }
        string nowText = now.ToString();
        SayMove(OZG_Words.W3("STR_OZG_THOUSAND_SAID_WRITE", who, pointsText, nowText));
        if (now >= OZG_ThousandConst.GOAL)
        {
            m_Total[i] = now;
            DgWonBy(i, "STR_OZG_THOUSAND_END");
            return;
        }
        if (m_Overtake)
        {
            for (int j = 0; j < m_Seats.Count(); j++)
            {
                if (j == i || m_Gone.Find(j) >= 0)
                    continue;
                if (m_Total[j] > was && m_Total[j] < now)
                    ThTakeOff(j, OZG_ThousandConst.OVERTAKE_LOSS, "STR_OZG_THOUSAND_SAID_OVERTAKEN");
            }
        }
        m_Total[i] = now;
        m_Entered[i] = 1;
        m_BarrelTries[i] = 0;
        ThSayStands(i);
        DgPassTurn();
    }

    override void Moves(int seat, array<string> into)
    {
        into.Clear();
        if (m_Over || seat != DgCurrent())
            return;
        if (m_Phase == 0)
        {
            into.Insert(OZG_DiceGameConst.M_THROW);
            return;
        }
        if (m_Phase == 1)
        {
            ThSets(into);
            return;
        }
        into.Insert(OZG_DiceGameConst.M_THROW);
        if (MayWrite())
            into.Insert(OZG_ThousandConst.M_WRITE);
    }

    override string PublicView()
    {
        OZG_GPublic v = new OZG_GPublic();
        v.GameId = GameId();
        for (int i = 0; i < m_Seats.Count(); i++)
        {
            string key = "STR_OZG_THOUSAND_SEAT";
            if (OnBarrel(i))
                key = "STR_OZG_THOUSAND_SEAT_BARREL";
            // the total, the bolts in a row, the tries on the barrel (the window's plate)
            string totalText = m_Total[i].ToString();
            string boltsText = m_Bolts[i].ToString();
            string triesText = m_BarrelTries[i].ToString();
            string line = OZG_Words.W3(key, totalText, boltsText, triesText);
            OZG_GSeat g = DgPlate(m_Seats[i], "", line);
            if (m_Gone.Find(i) >= 0)
                g.Out = 1;
            v.SeatList.Insert(g);
        }
        // whose dice lie on the table: the seat in turn's (the winner's once it is over)
        int thrower = -1;
        if (m_Turn >= 0 && m_Turn < m_Seats.Count())
            thrower = m_Seats[m_Turn];
        OZG_GZone thrown = DgZone("throw", OZG_Words.W0("STR_OZG_THOUSAND_THROW"), m_Throw);
        thrown.DiceSeat = thrower;
        thrown.DicePlaces.Copy(m_ThrowSlots);
        v.Zones.Insert(thrown);
        // the canvas: the dice put aside drawn as dice, the turn's points in a box of
        // their own
        OZG_GZone aside = DgZone("aside", OZG_Words.W0("STR_OZG_THOUSAND_ASIDE"), m_Aside);
        aside.DiceSeat = thrower;
        aside.DicePlaces.Copy(m_AsideSlots);
        v.Zones.Insert(aside);
        // the rest of the last throw, lying where it fell until it is thrown again
        OZG_GZone lie = DgZone("lie", "", m_Lie);
        lie.DiceSeat = thrower;
        lie.DicePlaces.Copy(m_LieSlots);
        v.Zones.Insert(lie);
        // the turn's points; and for the window what writing them down does now, and how
        // many the turn must make to count
        OZG_GZone turn = new OZG_GZone();
        turn.Id = "turn";
        turn.Label = OZG_Words.W0("STR_OZG_THOUSAND_TURN");
        int need = 0;
        int kind = OZG_ThousandConst.WRITE_KEPT;
        if (!m_Over)
            kind = ThWriteKind(m_Turn, m_TurnPoints, need);
        string turnText = m_TurnPoints.ToString();
        string kindText = kind.ToString();
        string needText = need.ToString();
        turn.Line = OZG_Words.W3("STR_OZG_DWIN_NUMBER", turnText, kindText, needText);
        v.Zones.Insert(turn);
        if (m_Over)
        {
            v.Ended = 1;
            v.Result = m_End;
            v.Status = m_End;
        }
        else
        {
            v.Awaited.Insert(DgCurrent());
            v.Status = OZG_Words.W1("STR_OZG_DICE_TURN", OZG_Words.SeatArg(DgCurrent()));
        }
        return DgPublicOut(v);
    }

    override string SeatView(int seat)
    {
        OZG_GPrivate v = new OZG_GPrivate();
        array<string> can = new array<string>();
        Moves(seat, can);
        for (int i = 0; i < can.Count(); i++)
        {
            string m = can[i];
            OZG_GButton b;
            if (m.IndexOf(OZG_ThousandConst.M_SET) == 0)
            {
                array<int> values = new array<int>();
                ThValues(m, values);
                b = OZG_GButton.Make(m, OZG_Words.W2("STR_OZG_THOUSAND_BTN_SET", OZG_DiceText.Line(values), ThPoints(values).ToString()), 0, i);
            }
            else if (m == OZG_ThousandConst.M_WRITE)
            {
                int need;
                string writeKey = "STR_OZG_THOUSAND_BTN_WRITE";
                if (ThWriteKind(m_Turn, m_TurnPoints, need) != OZG_ThousandConst.WRITE_KEPT)
                    writeKey = "STR_OZG_DWIN_TH_WRITE_LOST";
                string writePoints = m_TurnPoints.ToString();
                b = OZG_GButton.Make(m, OZG_Words.W1(writeKey, writePoints), -1, i);
            }
            else
            {
                int n = m_Left;
                if (n <= 0)
                    n = 5;
                b = OZG_GButton.Make(m, OZG_Words.W1("STR_OZG_THOUSAND_BTN_THROW", n.ToString()), -1, i);
                b.Hot = 1;
            }
            v.Buttons.Insert(b);
        }
        if (seat == DgCurrent())
            v.Status = OZG_Words.W0("STR_OZG_DICE_YOUR_TURN");
        return DgPrivateText(v);
    }

    // The moves say their own words (SayMove); these word the lines of a log written
    // before they did.
    override void MoveWords(string move, array<string> into)
    {
        into.Clear();
        if (move.IndexOf(OZG_ThousandConst.M_SET) == 0)
        {
            into.Insert("STR_OZG_THOUSAND_LOG_SET");
            return;
        }
        if (move == OZG_ThousandConst.M_WRITE)
        {
            into.Insert("STR_OZG_THOUSAND_LOG_WRITE");
            return;
        }
        super.MoveWords(move, into);
    }

    override string BotMove(int seat, OZG_Random chance)
    {
        if (m_Over || seat != DgCurrent())
            return "";
        if (m_Phase == 1)
        {
            // The set worth most.
            array<string> sets = new array<string>();
            ThSets(sets);
            string best = "";
            int bestPoints = -1;
            for (int k = 0; k < sets.Count(); k++)
            {
                array<int> values = new array<int>();
                ThValues(sets[k], values);
                int p = ThPoints(values);
                if (p > bestPoints)
                {
                    bestPoints = p;
                    best = sets[k];
                }
            }
            return best;
        }
        if (m_Phase == 2 && MayWrite())
        {
            // Writes the sooner the fewer dice are left to throw; throws on
            // rather than write into a pit while three dice or more are left;
            // never writes what would be lost, and out of a pit writes at once.
            int left = m_Left;
            bool enough = m_TurnPoints >= 300;
            if (left <= 3 && m_TurnPoints >= 100)
                enough = true;
            if (left <= 2 && m_TurnPoints >= 50)
                enough = true;
            int now = m_Total[m_Turn] + m_TurnPoints;
            if (m_Pits && ThPitTop(now) > 0 && left >= 3)
                enough = false;
            int need;
            int kind = ThWriteKind(m_Turn, m_TurnPoints, need);
            if (kind != OZG_ThousandConst.WRITE_KEPT)
                enough = false;
            else if (OnBarrel(m_Turn) || ThInPit(m_Turn) > 0)
                enough = true;
            if (enough)
                return OZG_ThousandConst.M_WRITE;
        }
        return OZG_DiceGameConst.M_THROW;
    }

    override string Brief()
    {
        string s = super.Brief() + " totals=" + Ints(m_Total, ",");
        s = s + " bolts=" + Ints(m_Bolts, ",") + " barrel=" + Ints(m_BarrelTries, ",");
        return s;
    }

    override string Everything()
    {
        string s = super.Everything() + " totals=" + Ints(m_Total, ",");
        s = s + " turn=" + m_TurnPoints.ToString() + " phase=" + m_Phase.ToString();
        s = s + " throw=" + Ints(m_Throw, " ");
        return s;
    }
}
