// The flights of the later card games' table (ochko, hold'em, preferans,
// bridge: OZG_GPublic), as OZG_FlightPlan.c has durak's. The window has drawn
// the new view already; what moved since the view before flies from where it
// was to where it is. Until 2026-12-24 nothing flew at these games: the deal
// was heard, and the cards lay on the table at once.
//
// A deal goes a card at a time round the table from the dealer's left, out of
// the deck in his hands, once the shuffle has been heard. In play fly the
// cards a row in the middle gained -- the board's from the dealer, a trick's
// from whoever laid each -- and the cards drawn from the stock (ochko).
class OZG_GenFlightPlan
{
    static const float DEAL = 0.30;       // a card dealt
    static const float DEAL_GAP = 0.02;   // between two cards dealt, at the least
    static const float BOARD = 0.40;      // a card turned up on the board
    static const float BOARD_GAP = 0.16;  // between two of a flop
    static const float ONE = 0.35;        // a card laid, drawn or moved along its row
    static const float DRAW_GAP = 0.09;   // between two cards drawn
    static const int DECK_LAYERS = 6;     // the backs the dealer's deck shows

    protected OZG_GameMenu m_Menu;
    protected OZG_WView m_WasV;
    protected OZG_GPublic m_Was;
    protected OZG_GPrivate m_WasOwn;
    protected OZG_WView m_NowV;
    protected OZG_GPublic m_Now;
    protected OZG_GPrivate m_NowOwn;
    protected int m_Flown;
    protected string m_Said;

    static void Make(OZG_GameMenu menu, OZG_WView wasV, OZG_GPublic was, OZG_GPrivate wasOwn, OZG_WView nowV, OZG_GPublic now, OZG_GPrivate nowOwn)
    {
        if (!menu || !wasV || !nowV || !now)
            return;
        OZG_GenFlightPlan p = new OZG_GenFlightPlan();
        p.m_Menu = menu;
        p.m_WasV = wasV;
        p.m_Was = was;
        p.m_WasOwn = wasOwn;
        p.m_NowV = nowV;
        p.m_Now = now;
        p.m_NowOwn = nowOwn;
        p.RunPlan();
    }

    protected void RunPlan()
    {
        if (m_NowV.PlaceId != m_WasV.PlaceId || m_NowV.GameId != m_WasV.GameId)
            return;
        bool played = m_WasV.St == OZG_Const.ST_PLAYING;
        if (m_NowV.St == OZG_Const.ST_PLAYING && !played)
        {
            FlyDeal();
        }
        else if (played && m_Was && m_NowV.St != OZG_Const.ST_LOBBY)
        {
            FlyRow();
            FlyDraws();
        }
        if (m_Flown > 0)
            OZG_Log.Dbg("flights rev " + m_NowV.Rev.ToString() + ": " + m_Said);
    }

    // ------------------------------------------------------------ small things

    // A card on its way. `stays`: it flies on over a newer view that leaves its
    // place as it was (OZG_GameMenu.LandMoved). `card`: what it lands as, where
    // the player's own line speaks of it -- his hand, the board; "" for any
    // other.
    protected void FlyOne(string picture, string pictureLand, OZG_CardSpot from, OZG_CardSpot to, float delay, float seconds, string reveal, bool stays, string card)
    {
        if (!from || !to)
            return;
        OZG_Flight f = m_Menu.Fly(picture, pictureLand, from, to, delay, seconds, reveal);
        if (!f)
            return;
        f.Dealt = stays;
        f.CardName = card;
        m_Flown++;
    }

    protected void SayCount(string what, int n)
    {
        if (n <= 0)
            return;
        if (m_Said != "")
            m_Said = m_Said + ", ";
        m_Said = m_Said + what + " " + n.ToString();
    }

    protected static int LookIn(array<int> looks, int i)
    {
        if (!looks || i < 0 || i >= looks.Count())
            return -1;
        return looks[i];
    }

    protected static OZG_GSeat SeatIn(OZG_GPublic pub, int no)
    {
        if (!pub || !pub.SeatList)
            return null;
        for (int i = 0; i < pub.SeatList.Count(); i++)
        {
            if (pub.SeatList[i].SeatNo == no)
                return pub.SeatList[i];
        }
        return null;
    }

    protected static OZG_GZone ZoneIn(OZG_GPublic pub, string id)
    {
        if (!pub || !pub.Zones)
            return null;
        for (int i = 0; i < pub.Zones.Count(); i++)
        {
            if (pub.Zones[i].Id == id)
                return pub.Zones[i];
        }
        return null;
    }

    // The cards a seat holds in a view: its backs, or its faces when they lie
    // open (OZG_GameMenu.GenSeatCards draws the one or the other).
    protected static int CountIn(OZG_GPublic pub, int no)
    {
        OZG_GSeat g = SeatIn(pub, no);
        if (!g)
            return 0;
        if (g.Faces.Count() > 0)
            return g.Faces.Count();
        return g.Backs.Count();
    }

    // The seat that deals, by its mark: the dealer, the button, the banker; -1
    // when none has it.
    protected int DealerAt()
    {
        for (int i = 0; i < m_Now.SeatList.Count(); i++)
        {
            if (m_Now.SeatList[i].Mark == 1)
                return i;
        }
        return -1;
    }

    // Where the deck is while it is dealt from: in the dealer's hands, the
    // middle of his fan; with this player's own deal, where his frame laid it
    // on the table (OZG_GameMenu.SpotOfDeck).
    protected OZG_CardSpot DeckSpot()
    {
        int at = DealerAt();
        if (at >= 0)
        {
            int no = m_Now.SeatList[at].SeatNo;
            OZG_CardSpot his = m_Menu.SpotOfFan(m_NowV, no, -1, 0);
            if (his)
                return his;
        }
        return m_Menu.SpotOfDeck();
    }

    // ------------------------------------------------------------ the deal

    protected void FlyDeal()
    {
        float start = OZG_Sounds.LengthOf(OZG_SoundIds.SHUFFLE) / 1000.0;
        float run = OZG_Sounds.LengthOf(OZG_SoundIds.DEAL) / 1000.0;
        int seats = m_Now.SeatList.Count();
        int s;
        int cards;
        int total = 0;
        int rounds = 0;
        for (s = 0; s < seats; s++)
        {
            cards = DealtTo(m_Now.SeatList[s]);
            total = total + cards;
            if (cards > rounds)
                rounds = cards;
        }
        // Ochko deals nothing before the bets: its cards are drawn one by one.
        if (total == 0)
            return;
        int talon = 0;
        OZG_GZone aside = ZoneIn(m_Now, "talon");
        if (aside)
            talon = aside.Backs;
        total = total + talon;
        float gap = DEAL_GAP;
        if (total > 1)
            gap = (run - DEAL) / (total - 1);
        if (gap < DEAL_GAP)
            gap = DEAL_GAP;

        OZG_CardSpot from = DeckSpot();
        ShowDeck(from, start, total * gap);
        int first = DealerAt() + 1;
        int k = 0;
        for (int round = 0; round < rounds; round++)
        {
            for (s = 0; s < seats; s++)
            {
                int at = (first + s) % seats;
                if (FlyDealt(m_Now.SeatList[at], round, from, start + k * gap))
                    k++;
            }
            if (round > 0)
                continue;
            for (int t = 0; t < talon; t++)
            {
                int look = -1;
                if (t == talon - 1)
                    look = aside.BackLook;
                string back = m_Menu.PictureOfBack(look);
                string slot = OZG_GameMenu.SlotOfPile(t);
                OZG_CardSpot lies = m_Menu.SpotOfPile(t);
                FlyOne(back, "", from, lies, start + k * gap, DEAL, slot, true, "");
                k++;
            }
        }
        SayCount("dealt", k);
    }

    // How many cards a seat is dealt: this player's own are in his half.
    protected int DealtTo(OZG_GSeat g)
    {
        if (g.SeatNo == m_NowV.Mine)
        {
            if (!m_NowOwn)
                return 0;
            return m_NowOwn.Held.Count();
        }
        return g.Backs.Count();
    }

    // The n-th card of a seat's hand, from the deck to its place there; this
    // player's own turns face up on its way. Whether the seat has an n-th card.
    protected bool FlyDealt(OZG_GSeat g, int n, OZG_CardSpot from, float at)
    {
        if (n >= DealtTo(g))
            return false;
        if (g.SeatNo == m_NowV.Mine)
        {
            FlyMine(n, from, at, DEAL);
            return true;
        }
        string back = m_Menu.PictureOfBack(g.Backs[n]);
        string slot = OZG_GameMenu.SlotOfFan(g.SeatNo, n);
        OZG_CardSpot to = m_Menu.SpotOfFan(m_NowV, g.SeatNo, n, g.Backs.Count());
        FlyOne(back, "", from, to, at, DEAL, slot, true, "");
        return true;
    }

    // The i-th card of this player's hand, in the order the window shows it.
    protected void FlyMine(int i, OZG_CardSpot from, float at, float seconds)
    {
        string card = m_NowOwn.Held[i];
        int look = LookIn(m_NowOwn.HeldLooks, i);
        string back = m_Menu.PictureOfBack(look);
        string face = m_Menu.PictureOfFace(card, look);
        string slot = OZG_GameMenu.SlotOfHand(i);
        OZG_CardSpot to = m_Menu.SpotOfHand(i, m_NowOwn.Held.Count());
        FlyOne(back, face, from, to, at, seconds, slot, true, card);
    }

    // The deck while it is shuffled and dealt from: a few backs, the top one at
    // `top`, that lie still. A deck dealt out whole (bridge, preferans) thins to
    // nothing as it goes; the rest of any other goes with the last card.
    protected void ShowDeck(OZG_CardSpot top, float start, float run)
    {
        string back = m_Menu.PictureOfBack(-1);
        for (int k = 0; k < DECK_LAYERS; k++)
        {
            int under = DECK_LAYERS - 1 - k;
            OZG_CardSpot lies = OZG_CardSpot.Make(top.X + under * 1.2, top.Y + under * 1.6, top.W, top.H, top.Turn);
            float until = start + run;
            if (m_Now.Dealt == 1)
                until = start + run * (under + 1) / DECK_LAYERS;
            FlyOne(back, "", lies, lies, 0, until, "", true, "");
        }
    }

    // ------------------------------------------------------------ in play

    // The row in the middle: hold'em's board, a trick.
    protected static OZG_GZone RowIn(OZG_GPublic pub)
    {
        OZG_GZone row = ZoneIn(pub, "board");
        if (!row)
            row = ZoneIn(pub, "trick");
        return row;
    }

    // How many cards of the row lay there before: all it had, when the row
    // begins with them; none when it is another row (a new trick).
    protected static int KeptIn(OZG_GZone was, OZG_GZone now)
    {
        if (!was)
            return 0;
        int n = was.Faces.Count();
        if (n > now.Faces.Count())
            return 0;
        for (int i = 0; i < n; i++)
        {
            if (was.Faces[i] != now.Faces[i])
                return 0;
        }
        return n;
    }

    protected void FlyRow()
    {
        OZG_GZone was = RowIn(m_Was);
        OZG_GZone now = RowIn(m_Now);
        if (!now)
            return;
        int n = now.Faces.Count();
        int kept = KeptIn(was, now);
        if (n == kept)
            return;
        bool board = now.Id == "board";
        int k;
        int look;
        string card;
        string face;
        string slot;
        OZG_CardSpot from;
        OZG_CardSpot to;
        // The row is laid from its middle, so a longer one moves the cards that
        // lay there: they slide to their new places.
        for (k = 0; k < kept; k++)
        {
            card = now.Faces[k];
            look = LookIn(now.Looks, k);
            face = m_Menu.PictureOfFace(card, look);
            slot = OZG_GameMenu.SlotOfRow(k);
            from = m_Menu.SpotOfRow(kept, k);
            to = m_Menu.SpotOfRow(n, k);
            FlyOne(face, "", from, to, 0, ONE, slot, board, "");
        }
        for (k = kept; k < n; k++)
        {
            card = now.Faces[k];
            look = LookIn(now.Looks, k);
            face = m_Menu.PictureOfFace(card, look);
            slot = OZG_GameMenu.SlotOfRow(k);
            to = m_Menu.SpotOfRow(n, k);
            int j = k - kept;
            string first = m_Menu.PictureOfBack(look);
            if (board)
            {
                FlyOne(first, face, DeckSpot(), to, j * BOARD_GAP, BOARD, slot, true, card);
                continue;
            }
            bool seen = false;
            from = FromSeat(LookIn(now.By, k), card, seen);
            if (seen)
                first = face;
            FlyOne(first, face, from, to, j * DRAW_GAP, ONE, slot, false, "");
        }
        if (board)
            SayCount("board", n - kept);
        else
            SayCount("laid", n - kept);
    }

    // Where a card a seat laid comes from: mine, and one of a hand laid open,
    // from its place there, seen all the way; another's from the middle of the
    // seat's fan. Null when the seat cannot be told.
    protected OZG_CardSpot FromSeat(int seat, string card, out bool seen)
    {
        seen = false;
        int at;
        if (seat == m_WasV.Mine && m_WasOwn)
        {
            at = m_WasOwn.Held.Find(card);
            if (at >= 0)
            {
                seen = true;
                return m_Menu.SpotOfHand(at, m_WasOwn.Held.Count());
            }
        }
        OZG_GSeat g = SeatIn(m_Was, seat);
        if (g)
        {
            at = g.Faces.Find(card);
            if (at >= 0)
            {
                seen = true;
                return m_Menu.SpotOfOpenFan(m_WasV, seat, at, g.Faces.Count());
            }
        }
        return m_Menu.SpotOfFan(m_NowV, seat, -1, 0);
    }

    // What the stock lost went to the hands that grew, each card the newest of
    // its hand (ochko).
    protected void FlyDraws()
    {
        OZG_GZone was = ZoneIn(m_Was, "stock");
        OZG_GZone now = ZoneIn(m_Now, "stock");
        if (!was || !now)
            return;
        int drawn = was.Backs - now.Backs;
        int k = 0;
        for (int s = 0; s < m_Now.SeatList.Count() && k < drawn; s++)
        {
            OZG_GSeat g = m_Now.SeatList[s];
            int count = CountIn(m_Now, g.SeatNo);
            int got = count - CountIn(m_Was, g.SeatNo);
            for (int j = 0; j < got && k < drawn; j++)
            {
                FlyDrawn(g, count, count - got + j, j, was.Backs - k, k * DRAW_GAP);
                k++;
            }
        }
        SayCount("drawn", k);
    }

    // A card drawn by a seat: the `idx`-th of the `count` it holds now, its
    // `j`-th new one, off a stock of `stock` cards. This player's own and one of
    // a hand laid open turn face up on their way.
    protected void FlyDrawn(OZG_GSeat g, int count, int idx, int j, int stock, float at)
    {
        OZG_CardSpot from = m_Menu.SpotOfPile(stock - 1);
        if (g.SeatNo == m_NowV.Mine)
        {
            int mine = NewOfMine(j);
            if (mine >= 0)
                FlyMine(mine, from, at, ONE);
            return;
        }
        string slot = OZG_GameMenu.SlotOfFan(g.SeatNo, idx);
        if (g.Faces.Count() > 0)
        {
            int look = LookIn(g.FaceLooks, idx);
            string shown = g.Faces[idx];
            string face = m_Menu.PictureOfFace(shown, look);
            string down = m_Menu.PictureOfBack(look);
            OZG_CardSpot open = m_Menu.SpotOfOpenFan(m_NowV, g.SeatNo, idx, count);
            FlyOne(down, face, from, open, at, ONE, slot, true, "");
            return;
        }
        string back = m_Menu.PictureOfBack(LookIn(g.Backs, idx));
        OZG_CardSpot to = m_Menu.SpotOfFan(m_NowV, g.SeatNo, idx, count);
        FlyOne(back, "", from, to, at, ONE, slot, true, "");
    }

    // The place in my hand of the j-th card that was not in it before; -1 for
    // none.
    protected int NewOfMine(int j)
    {
        if (!m_NowOwn)
            return -1;
        int k = 0;
        for (int i = 0; i < m_NowOwn.Held.Count(); i++)
        {
            if (m_WasOwn && m_WasOwn.Held.Find(m_NowOwn.Held[i]) >= 0)
                continue;
            if (k == j)
                return i;
            k++;
        }
        return -1;
    }
}
