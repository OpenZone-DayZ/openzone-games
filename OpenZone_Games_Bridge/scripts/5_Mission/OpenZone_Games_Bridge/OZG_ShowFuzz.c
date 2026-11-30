// Hands laid open and closed by chance between the moves of a fuzzed game (the
// show-hand design), and what must hold after every change: a hand its player
// laid open shows no back and every card it holds as a face, a hand that may
// be opened shows no face, a hand with nothing to open or close shows no back
// -- in the public view everybody gets.
//
//   fuzz  ... show=<per mille of moves>   (durak)
//   gfuzz ... show=<per mille of moves>   (the later games)
class OZG_ShowFuzz
{
    static int s_Opened;
    static int s_Closed;
    static int s_Refused;

    static void Reset()
    {
        s_Opened = 0;
        s_Closed = 0;
        s_Refused = 0;
    }

    static string Said()
    {
        string s = ", hands opened " + s_Opened.ToString();
        s = s + ", closed " + s_Closed.ToString();
        s = s + ", refused " + s_Refused.ToString();
        return s;
    }

    // A seat by chance opens or closes its hand, whichever it may; now and
    // then it asks for the other one, which the game must refuse.
    static string ShowOne(OZG_Game game, array<int> seats, OZG_Random chance)
    {
        int seat = seats[chance.Below(seats.Count())];
        int state = game.ShowState(seat);
        string refusal;
        bool wrong = chance.Below(5) == 0;
        if (wrong)
        {
            bool askOpen = state != OZG_Const.HAND_MAY_OPEN;
            if (game.ShowHand(seat, askOpen, refusal))
                return "seat " + seat.ToString() + " in state " + state.ToString() + " was let " + OpenWord(askOpen);
            s_Refused++;
            return "";
        }
        if (state == OZG_Const.HAND_NOTHING)
            return "";
        bool open = state == OZG_Const.HAND_MAY_OPEN;
        if (!game.ShowHand(seat, open, refusal))
            return "seat " + seat.ToString() + " in state " + state.ToString() + " was refused " + OpenWord(open) + ": " + refusal;
        if (open)
            s_Opened++;
        else
            s_Closed++;
        return "";
    }

    protected static string OpenWord(bool open)
    {
        if (open)
            return "to open";
        return "to close";
    }

    // Durak's public view against what the game says of each hand.
    static string CheckDurak(OZG_Game game, array<int> seats)
    {
        OZG_DurakPublic pub;
        string err;
        if (!JsonFileLoader<OZG_DurakPublic>.LoadData(game.PublicView(), pub, err) || !pub || !pub.SeatList)
            return "the public view does not read: " + err;
        for (int i = 0; i < pub.SeatList.Count(); i++)
        {
            OZG_DurakSeatPublic g = pub.SeatList[i];
            if (!g || !g.Backs || !g.Faces || !g.FaceLooks)
                return "a public seat lacks its lists";
            int state = game.ShowState(g.SeatNo);
            int backs = g.Backs.Count();
            int faces = g.Faces.Count();
            string at = "seat " + g.SeatNo.ToString() + " state " + state.ToString();
            at = at + " cards " + g.CardCount.ToString() + " backs " + backs.ToString() + " faces " + faces.ToString();
            if (g.FaceLooks.Count() != faces)
                return at + ": looks beside the faces " + g.FaceLooks.Count().ToString();
            if (state == OZG_Const.HAND_MAY_CLOSE && (backs != 0 || faces != g.CardCount))
                return at + ": a hand laid open";
            if (state == OZG_Const.HAND_MAY_OPEN && (faces != 0 || backs != g.CardCount))
                return at + ": a hand that may be opened";
            if (state == OZG_Const.HAND_NOTHING && g.CardCount != 0)
                return at + ": nothing to open with cards in hand";
        }
        return "";
    }

    // A later game's public view against what the game says of each hand,
    // and against the seat's own half (its whole hand).
    static string CheckGeneric(OZG_Game game, array<int> seats)
    {
        OZG_GPublic pub = new OZG_GPublic();
        string err;
        if (!JsonFileLoader<OZG_GPublic>.LoadData(game.PublicView(), pub, err))
            return "the public view does not read: " + err;
        for (int k = 0; k < seats.Count(); k++)
        {
            int seat = seats[k];
            OZG_GSeat g = null;
            for (int i = 0; i < pub.SeatList.Count(); i++)
            {
                if (pub.SeatList[i] && pub.SeatList[i].SeatNo == seat)
                    g = pub.SeatList[i];
            }
            if (!g)
                continue;
            OZG_GPrivate own = new OZG_GPrivate();
            if (!JsonFileLoader<OZG_GPrivate>.LoadData(game.SeatView(seat), own, err))
                return "the view of seat " + seat.ToString() + " does not read: " + err;
            int state = game.ShowState(seat);
            int backs = g.Backs.Count();
            int faces = g.Faces.Count();
            int held = own.Held.Count();
            string at = "seat " + seat.ToString() + " state " + state.ToString();
            at = at + " held " + held.ToString() + " backs " + backs.ToString() + " faces " + faces.ToString();
            if (state == OZG_Const.HAND_MAY_CLOSE && (backs != 0 || faces != held))
                return at + ": a hand laid open";
            if (state == OZG_Const.HAND_MAY_OPEN && (faces != 0 || backs != held))
                return at + ": a hand that may be opened";
            if (state == OZG_Const.HAND_NOTHING && backs != 0)
                return at + ": backs where nothing may be opened";
        }
        return "";
    }
}
