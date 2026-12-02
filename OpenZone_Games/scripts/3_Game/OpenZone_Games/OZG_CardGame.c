// What the games after durak share (stakes-and-games design §2): the cards of
// a deal handed over, the reads and notices of the hands that lie face down,
// the check that every card of the deal is somewhere exactly once, the way a
// hand is sorted and the helpers of the table view (§4).
//
// A game below tells its base where its cards are through the protected
// methods of the first block; its state stays its own class, which JSON saves.
class OZG_CardGame : OZG_Game
{
    // ---- what a game tells its base ------------------------------------------

    // The records of the deal: the state's own array.
    protected array<ref OZG_DealCard> DealtList()
    {
        return null;
    }

    // The seats dealt in, in their order around the mat.
    protected int SeatsIn()
    {
        return 0;
    }

    // The session's number of the seat at index i.
    protected int SeatNoAt(int i)
    {
        return -1;
    }

    // The cards seat index i holds that the rules lay face down for the
    // others (a hand its player laid open by choice: FaceDownAt).
    protected void HiddenAt(int i, array<string> into)
    {
        into.Clear();
    }

    // The cards of seat index i that the rules lay face up for everybody.
    protected void ShownAt(int i, array<string> into)
    {
        into.Clear();
    }

    // Every other card that lies face up for everybody now: the table.
    protected void TableUp(array<string> into)
    {
        into.Clear();
    }

    // The card on top of a pile that lies back up, "" when none.
    protected string StockTop()
    {
        return "";
    }

    // Every card of the deal, wherever it lies now.
    protected void AllCards(array<string> into)
    {
        into.Clear();
    }

    // The seats whose players laid their hands open by choice (show-hand
    // design), by index: the state's own list, so that a save keeps it.
    protected array<int> ShownList()
    {
        return null;
    }

    // ---- a hand shown by choice ----------------------------------------------
    //
    // HiddenAt and ShownAt say what the rules lay face down and face up; a hand
    // its player laid open lies face up whatever the rules say. Everything the
    // base makes of a hand asks these two.

    protected bool ChoseOpen(int i)
    {
        array<int> shown = ShownList();
        return shown && shown.Find(i) >= 0;
    }

    protected void FaceDownAt(int i, array<string> into)
    {
        HiddenAt(i, into);
        if (ChoseOpen(i))
            into.Clear();
    }

    protected void FaceUpAt(int i, array<string> into)
    {
        ShownAt(i, into);
        if (!ChoseOpen(i))
            return;
        array<string> down = new array<string>();
        HiddenAt(i, down);
        for (int k = 0; k < down.Count(); k++)
            into.Insert(down[k]);
    }

    override int ShowState(int seat)
    {
        int i = IndexOfSeatNo(seat);
        if (i < 0)
            return OZG_Const.HAND_NOTHING;
        // Nothing the rules lay face down: no cards, or a hand the rules
        // opened (a dummy, a showdown), which no choice closes.
        array<string> down = new array<string>();
        HiddenAt(i, down);
        if (down.Count() == 0)
            return OZG_Const.HAND_NOTHING;
        if (ChoseOpen(i))
            return OZG_Const.HAND_MAY_CLOSE;
        return OZG_Const.HAND_MAY_OPEN;
    }

    override bool ShowHand(int seat, bool open, out string refusal)
    {
        refusal = OZG_Const.SAY_CANNOT;
        array<int> shown = ShownList();
        int i = IndexOfSeatNo(seat);
        if (!shown || i < 0)
            return false;
        int state = ShowState(seat);
        if (open)
        {
            if (state != OZG_Const.HAND_MAY_OPEN)
                return false;
            shown.Insert(i);
            HearSound(OZG_SoundIds.TRUMP);
        }
        else
        {
            if (state != OZG_Const.HAND_MAY_CLOSE)
                return false;
            shown.RemoveItem(i);
            HearSound(OZG_SoundIds.PICKUP);
        }
        refusal = "";
        return true;
    }

    // ---- sleights (card sharp's design §6.7; the later games since 2026-11-30) --
    //
    // The same changes durak takes, kept true here for the four later games:
    // a game below says where a seat's hand lies, which names its deal has
    // used up, whether a seat may be touched now, where a thrown card goes and
    // what the rules settle after a change (SleightKind says which kinds it
    // takes at all). Every card of the deal stays somewhere exactly once: a
    // card brought in joins the records, a card taken out leaves them and its
    // name is never given again in this deal.

    // The hand of seat index i: the state's own array; null for no such seat.
    protected array<string> HandList(int i)
    {
        return null;
    }

    // The names sleights took out of the deal: the state's own array.
    protected array<string> GoneList()
    {
        return null;
    }

    // May a sleight touch seat index i now? Says why not.
    protected bool SleightSeatOk(int i, out string refusal)
    {
        refusal = OZG_Const.NO_OVER;
        return false;
    }

    override bool SleightOpenTo(int seat)
    {
        int i = IndexOfSeatNo(seat);
        if (i < 0)
            return false;
        string why;
        return SleightSeatOk(i, why);
    }

    // Where a card thrown to the discards goes: the state's own pile.
    protected array<string> ThrowList()
    {
        return null;
    }

    // After a sleight changed the hand of seat index i: what the rules
    // settle (a hand gone over twenty-one at ochko).
    protected void SleightMend(int i)
    {
    }

    // Any card with a rank and a suit; a card of a rank the game does not deal
    // is simply a low one. A joker has neither.
    override bool SleightTakes(string face)
    {
        return OZG_Cards.RankOf(face) >= 0 && OZG_Cards.SuitOf(face) != "";
    }

    override string SleightName(string face)
    {
        string plain = OZG_Cards.FaceOf(face);
        array<string> gone = GoneList();
        if (plain == "" || !gone)
            return "";
        for (int k = 0; k < 100000; k++)
        {
            string name = OZG_Cards.CopyNamed(plain, k);
            if (!RecOf(name) && gone.Find(name) < 0)
                return name;
        }
        return "";
    }

    override bool SleightHolds(int seat, string card)
    {
        int i = IndexOfSeatNo(seat);
        if (i < 0 || card == "")
            return false;
        array<string> held = HandList(i);
        return held && held.Find(card) >= 0;
    }

    // The index of a seat a sleight of this kind may touch now, or -1 with
    // the refusal.
    protected int SleightSeatAt(int seat, string kind, out string refusal)
    {
        refusal = OZG_Const.SAY_SLEIGHT_NO_KIND;
        if (!SleightKind(kind) || !GoneList() || !DealtList())
            return -1;
        int i = IndexOfSeatNo(seat);
        if (i < 0 || !HandList(i))
        {
            refusal = OZG_Const.NO_SEAT;
            return -1;
        }
        if (!SleightSeatOk(i, refusal))
            return -1;
        refusal = "";
        return i;
    }

    // A card that may come in: one the game takes, by a name the deal has not
    // used.
    protected bool Newcomer(OZG_DealCard card, out string refusal)
    {
        refusal = OZG_Const.NO_CARD;
        if (!card || !OZG_Cards.IsCard(card.Name) || !SleightTakes(card.Name))
            return false;
        if (RecOf(card.Name) || GoneList().Find(card.Name) >= 0)
            return false;
        refusal = "";
        return true;
    }

    // The record of a card of the deal out, its name kept among the gone.
    protected void Forget(string card)
    {
        array<ref OZG_DealCard> dealt = DealtList();
        for (int d = 0; d < dealt.Count(); d++)
        {
            if (dealt[d] && dealt[d].Name == card)
            {
                dealt.RemoveOrdered(d);
                break;
            }
        }
        array<string> gone = GoneList();
        if (gone.Find(card) < 0)
            gone.Insert(card);
    }

    override bool SleightIn(int seat, OZG_DealCard card, out string refusal)
    {
        int i = SleightSeatAt(seat, OZG_Const.SLEIGHT_SLIP, refusal);
        if (i < 0)
            return false;
        if (!Newcomer(card, refusal))
            return false;
        DealtList().Insert(card.Copy());
        HandList(i).Insert(card.Name);
        SleightMend(i);
        return true;
    }

    // A card out of a hand and out of the deal: what changes a hand's count
    // the way a slip does, so a game that takes no slip takes none of it.
    override bool SleightOut(int seat, string card, out string refusal)
    {
        int i = SleightSeatAt(seat, OZG_Const.SLEIGHT_SLIP, refusal);
        if (i < 0)
            return false;
        array<string> held = HandList(i);
        int at = held.Find(card);
        if (at < 0)
        {
            refusal = OZG_Const.NO_CARD;
            return false;
        }
        held.RemoveOrdered(at);
        Forget(card);
        SleightMend(i);
        return true;
    }

    override bool SleightSwap(int seat, string card, OZG_DealCard instead, out string refusal)
    {
        int i = SleightSeatAt(seat, OZG_Const.SLEIGHT_SWAP, refusal);
        if (i < 0)
            return false;
        array<string> held = HandList(i);
        int at = held.Find(card);
        if (at < 0)
        {
            refusal = OZG_Const.NO_CARD;
            return false;
        }
        if (!Newcomer(instead, refusal))
            return false;
        // The new card takes the old one's place in the hand: the count, and
        // the order, stay.
        held[at] = instead.Name;
        Forget(card);
        DealtList().Insert(instead.Copy());
        SleightMend(i);
        return true;
    }

    override bool SleightDiscard(int seat, string card, out string refusal)
    {
        int i = SleightSeatAt(seat, OZG_Const.SLEIGHT_THROW, refusal);
        if (i < 0)
            return false;
        array<string> pile = ThrowList();
        array<string> held = HandList(i);
        int at = held.Find(card);
        if (!pile || at < 0)
        {
            refusal = OZG_Const.NO_CARD;
            return false;
        }
        held.RemoveOrdered(at);
        pile.Insert(card);
        SleightMend(i);
        return true;
    }

    override void DealtRecords(array<ref OZG_DealCard> into)
    {
        into.Clear();
        array<ref OZG_DealCard> dealt = DealtList();
        if (!dealt)
            return;
        for (int k = 0; k < dealt.Count(); k++)
        {
            if (dealt[k])
                into.Insert(dealt[k].Copy());
        }
    }

    // The dealer's choice after the cards are dealt (card sharp's design
    // §6.5): each card he chose that the deal put elsewhere -- `stock`, or
    // another seat's hand -- changes places with a card of his own hand he did
    // not choose, so his hand keeps its count. A chosen card the deal does not
    // hold is passed over.
    protected void PickedIntoHand(array<string> stock)
    {
        if (!m_FirstCards || m_FirstCards.Count() == 0)
            return;
        int d = IndexOfSeatNo(m_FirstSeat);
        array<string> mine = HandList(d);
        if (d < 0 || !mine)
            return;
        int k;
        for (int p = 0; p < m_FirstCards.Count(); p++)
        {
            string want = m_FirstCards[p];
            if (mine.Find(want) >= 0)
                continue;
            int give = -1;
            for (k = 0; k < mine.Count() && give < 0; k++)
            {
                string held = mine[k];
                if (m_FirstCards.Find(held) < 0)
                    give = k;
            }
            if (give < 0)
                return;
            string given = mine[give];
            int there = -1;
            if (stock)
                there = stock.Find(want);
            if (there >= 0)
            {
                stock[there] = given;
                mine[give] = want;
                continue;
            }
            for (int s = 0; s < SeatsIn(); s++)
            {
                array<string> other = HandList(s);
                if (s == d || !other)
                    continue;
                int at = other.Find(want);
                if (at < 0)
                    continue;
                other[at] = given;
                mine[give] = want;
                break;
            }
        }
    }

    // A pile of face-down cards the window lays as durak's discards: the muck,
    // what sleights threw (zone "discards").
    protected OZG_GZone HeapZone(array<string> pile)
    {
        OZG_GZone z = ZoneOf("discards", OZG_Words.W0("STR_OZG_G_DISCARDS"), null, null);
        z.Backs = pile.Count();
        if (z.Backs > 0)
            z.BackLook = LookOf(pile[z.Backs - 1]);
        return z;
    }

    // A list of names as a reloaded state carries it, made anew by script:
    // empty when the save has none (a game saved before 2026-11-30).
    static array<string> NamesRead(array<string> loaded)
    {
        array<string> into = new array<string>();
        if (loaded)
            into.Copy(loaded);
        return into;
    }

    static array<int> IntsRead(array<int> loaded)
    {
        array<int> into = new array<int>();
        if (loaded)
            into.Copy(loaded);
        return into;
    }

    // ---- the trick finished last (bridge, preferans; since 2026-11-30) --------
    // It stays on the table to be seen until the next card is led: a finished
    // trick had left the table at once, with no pause to see it.

    static void LastTrickClear(array<string> cards, array<int> by)
    {
        cards.Clear();
        by.Clear();
    }

    // The words over it: who took it (by seat number), or none.
    static string LastTrickLabel(int winnerSeat)
    {
        if (winnerSeat < 0)
            return OZG_Words.W0("STR_OZG_G_LAST_TRICK_NONE");
        return OZG_Words.W1("STR_OZG_G_LAST_TRICK", OZG_Words.SeatArg(winnerSeat));
    }

    // A list of shown hands as a reloaded state carries it: kept when it is
    // there and holds seat indices only, a new empty one otherwise (a game
    // saved before 2026-11-30 has none).
    static array<int> ShownRead(array<int> loaded, int seats)
    {
        array<int> into = new array<int>();
        if (!loaded)
            return into;
        for (int i = 0; i < loaded.Count(); i++)
        {
            int at = loaded[i];
            if (at >= 0 && at < seats && into.Find(at) < 0)
                into.Insert(at);
        }
        return into;
    }

    // ---- the cards of a deal -------------------------------------------------

    // The cards this deal is dealt from: what the session read out of the
    // deck, or the game's whole set when nobody handed any. The records go
    // into `dealt` in the order they were handed over, the names into `deck`.
    protected void DeckOf(array<string> deck, array<ref OZG_DealCard> dealt)
    {
        deck.Clear();
        dealt.Clear();
        int f;
        if (m_Given)
        {
            for (f = 0; f < m_Given.Count(); f++)
            {
                dealt.Insert(m_Given[f].Copy());
                deck.Insert(m_Given[f].Name);
            }
            return;
        }
        CardsUsed(deck);
        for (f = 0; f < deck.Count(); f++)
            dealt.Insert(OZG_DealCard.Make(deck[f], 0));
    }

    protected OZG_DealCard RecOf(string card)
    {
        array<ref OZG_DealCard> dealt = DealtList();
        if (!dealt || card == "")
            return null;
        for (int i = 0; i < dealt.Count(); i++)
        {
            if (dealt[i] && dealt[i].Name == card)
                return dealt[i];
        }
        return null;
    }

    protected int LookOf(string card)
    {
        OZG_DealCard rec = RecOf(card);
        if (!rec)
            return 0;
        return rec.Look;
    }

    protected int IndexOfSeatNo(int seat)
    {
        int n = SeatsIn();
        for (int i = 0; i < n; i++)
        {
            if (SeatNoAt(i) == seat)
                return i;
        }
        return -1;
    }

    // A record of the cards a game reloaded: every record made anew by script
    // (the core's rule for what the JSON loader filled).
    static void Remade(array<ref OZG_DealCard> loaded, array<ref OZG_DealCard> into)
    {
        into.Clear();
        if (!loaded)
            return;
        for (int i = 0; i < loaded.Count(); i++)
        {
            if (loaded[i])
                into.Insert(loaded[i].Copy());
        }
    }

    // ---- a hand, sorted ------------------------------------------------------

    // By suit in the order given (`order` a string of suit letters), and in a
    // suit from the lowest rank up.
    static void SortBySuit(array<string> cards, string order)
    {
        int n = cards.Count();
        for (int i = 1; i < n; i++)
        {
            string c = cards[i];
            int key = SortKey(c, order);
            int j = i - 1;
            while (j >= 0 && SortKey(cards[j], order) > key)
            {
                cards[j + 1] = cards[j];
                j--;
            }
            cards[j + 1] = c;
        }
    }

    protected static int SortKey(string card, string order)
    {
        int suit = order.IndexOf(OZG_Cards.SuitOf(card));
        if (suit < 0)
            suit = 9;
        int rank = OZG_Cards.RankOf(card);
        int copy = OZG_Cards.CopyOf(card);
        int key = suit * 100;
        key = key + rank * 4;
        return key + copy;
    }

    // Takes `n` cards off the top of `stock` into `into`; fewer when the
    // stock runs out. Returns how many it took.
    static int Draw(array<string> stock, array<string> into, int n)
    {
        int took = 0;
        while (took < n && stock.Count() > 0)
        {
            into.Insert(stock[0]);
            stock.RemoveOrdered(0);
            took++;
        }
        return took;
    }

    // ---- tricks (bridge, preferans) ------------------------------------------

    // Does card c beat card b, b having been the best of the trick so far?
    // `trump` a suit letter, "" for none.
    static bool TrickBeats(string c, string b, string trump)
    {
        string sc = OZG_Cards.SuitOf(c);
        string sb = OZG_Cards.SuitOf(b);
        if (trump != "" && sc == trump && sb != trump)
            return true;
        if (sc == sb)
            return OZG_Cards.RankOf(c) > OZG_Cards.RankOf(b);
        return false;
    }

    // The index of the card that takes the trick; the first card led.
    static int TrickWinner(array<string> cards, string trump)
    {
        if (!cards || cards.Count() == 0)
            return -1;
        int best = 0;
        for (int k = 1; k < cards.Count(); k++)
        {
            if (TrickBeats(cards[k], cards[best], trump))
                best = k;
        }
        return best;
    }

    static bool HoldsSuit(array<string> hand, string suit)
    {
        if (suit == "")
            return false;
        for (int i = 0; i < hand.Count(); i++)
        {
            if (OZG_Cards.SuitOf(hand[i]) == suit)
                return true;
        }
        return false;
    }

    // May `card` of `hand` go on a trick led in `lead` ("" for the lead
    // itself)? Follow suit; with none, trump when `mustTrump` and one is held;
    // otherwise anything.
    static bool PlayAllowed(array<string> hand, string card, string lead, string trump, bool mustTrump)
    {
        if (hand.Find(card) < 0)
            return false;
        if (lead == "")
            return true;
        string suit = OZG_Cards.SuitOf(card);
        if (HoldsSuit(hand, lead))
            return suit == lead;
        if (mustTrump && trump != "" && HoldsSuit(hand, trump))
            return suit == trump;
        return true;
    }

    // ---- reads and notices (card sharp's design §4.4, §4.5) ------------------

    override void ReadsFor(int seat, string uid, array<ref OZG_WRead> into)
    {
        into.Clear();
        if (uid == "")
            return;
        int n = SeatsIn();
        array<string> hidden = new array<string>();
        for (int i = 0; i < n; i++)
        {
            int other = SeatNoAt(i);
            if (other == seat)
                continue;
            FaceDownAt(i, hidden);
            for (int h = 0; h < hidden.Count(); h++)
                ReadOne(other, hidden[h], uid, into);
        }
        string top = StockTop();
        if (top != "")
            ReadOne(-1, top, uid, into);
        // Faces: what lies face up for the seat.
        array<string> faces = new array<string>();
        FacesSeenBy(seat, faces);
        for (int k = 0; k < faces.Count(); k++)
            ReadFace(faces[k], uid, into);
    }

    protected void ReadOne(int where, string card, string uid, array<ref OZG_WRead> into)
    {
        OZG_DealCard rec = RecOf(card);
        if (!rec || !rec.ReadBy(uid))
            return;
        into.Insert(OZG_WRead.MakeBack(where, rec.Look, OZG_Cards.FaceOf(card), rec.Sign));
    }

    protected void ReadFace(string card, string uid, array<ref OZG_WRead> into)
    {
        OZG_DealCard rec = RecOf(card);
        if (!rec || !rec.ReadBy(uid))
            return;
        into.Insert(OZG_WRead.MakeFace(card, rec.Look, OZG_Cards.FaceOf(card), rec.Sign));
    }

    // The cards that lie face up for a seat: its own hand, every hand lying
    // open, the table.
    protected void FacesSeenBy(int seat, array<string> into)
    {
        into.Clear();
        array<string> cards = new array<string>();
        int h;
        int mine = IndexOfSeatNo(seat);
        if (mine >= 0)
        {
            FaceDownAt(mine, cards);
            for (h = 0; h < cards.Count(); h++)
                into.Insert(cards[h]);
        }
        int n = SeatsIn();
        for (int i = 0; i < n; i++)
        {
            FaceUpAt(i, cards);
            for (h = 0; h < cards.Count(); h++)
                into.Insert(cards[h]);
        }
        TableUp(cards);
        for (h = 0; h < cards.Count(); h++)
            into.Insert(cards[h]);
    }

    override bool AddNoticer(string card, string uid)
    {
        OZG_DealCard rec = RecOf(card);
        if (!rec || rec.Sign <= 0 || uid == "")
            return false;
        if (rec.Noticers.Find(uid) < 0)
            rec.Noticers.Insert(uid);
        return true;
    }

    override void NoticesFor(int seat, string uid, array<ref OZG_WNotice> into)
    {
        into.Clear();
        if (uid == "")
            return;
        int n = SeatsIn();
        int i;
        int h;
        array<string> cards = new array<string>();
        // Backs: the other seats' hidden hands and the top of a pile.
        for (i = 0; i < n; i++)
        {
            int other = SeatNoAt(i);
            if (other == seat)
                continue;
            FaceDownAt(i, cards);
            for (h = 0; h < cards.Count(); h++)
                NoticeBack(other, cards[h], uid, into);
        }
        string top = StockTop();
        if (top != "")
            NoticeBack(-1, top, uid, into);
        // Faces: what lies face up for the seat.
        FacesSeenBy(seat, cards);
        for (h = 0; h < cards.Count(); h++)
            NoticeFace(cards[h], uid, into);
    }

    protected void NoticeBack(int where, string card, string uid, array<ref OZG_WNotice> into)
    {
        OZG_DealCard rec = RecOf(card);
        if (!rec || !rec.NoticedBy(uid) || rec.ReadBy(uid))
            return;
        into.Insert(OZG_WNotice.MakeBack(where, rec.Look, rec.Sign));
    }

    protected void NoticeFace(string card, string uid, array<ref OZG_WNotice> into)
    {
        OZG_DealCard rec = RecOf(card);
        if (!rec || !rec.NoticedBy(uid) || rec.ReadBy(uid))
            return;
        into.Insert(OZG_WNotice.MakeFace(card, rec.Look, rec.Sign));
    }

    // ---- the check of a deal -------------------------------------------------

    // Every card the deal began with is somewhere exactly once.
    protected bool CardsSound(out string why)
    {
        why = "";
        array<ref OZG_DealCard> dealt = DealtList();
        if (!dealt)
        {
            why = "no deal";
            return false;
        }
        array<string> have = new array<string>();
        AllCards(have);
        array<string> want = new array<string>();
        int i;
        for (i = 0; i < dealt.Count(); i++)
        {
            if (!dealt[i])
            {
                why = "a card of the deal has no record";
                return false;
            }
            want.Insert(dealt[i].Name);
        }
        if (have.Count() != want.Count())
        {
            why = "cards: " + have.Count().ToString() + " of " + want.Count().ToString();
            return false;
        }
        for (i = 0; i < have.Count(); i++)
        {
            int at = want.Find(have[i]);
            if (at < 0)
            {
                why = "the card " + have[i] + " is there twice, or is not of this deal";
                return false;
            }
            want.RemoveOrdered(at);
        }
        return true;
    }

    // ---- the table view (design §4) ------------------------------------------

    // A seat as the view shows it: its hidden cards as backs, its open ones as
    // faces. The game adds the words.
    protected OZG_GSeat SeatShown(int i)
    {
        OZG_GSeat g = new OZG_GSeat();
        g.SeatNo = SeatNoAt(i);
        array<string> cards = new array<string>();
        FaceDownAt(i, cards);
        int k;
        for (k = 0; k < cards.Count(); k++)
            g.Backs.Insert(LookOf(cards[k]));
        g.Backs.Sort();
        FaceUpAt(i, cards);
        for (k = 0; k < cards.Count(); k++)
        {
            g.Faces.Insert(cards[k]);
            g.FaceLooks.Insert(LookOf(cards[k]));
        }
        return g;
    }

    // A pile of face-up cards, each with its look and who laid it.
    protected OZG_GZone ZoneOf(string id, string label, array<string> faces, array<int> by)
    {
        OZG_GZone z = new OZG_GZone();
        z.Id = id;
        z.Label = label;
        if (faces)
        {
            for (int k = 0; k < faces.Count(); k++)
            {
                z.Faces.Insert(faces[k]);
                z.Looks.Insert(LookOf(faces[k]));
                int who = -1;
                if (by && k < by.Count())
                    who = by[k];
                z.By.Insert(who);
            }
        }
        return z;
    }

    // A seat's hand in its window's order: the face-down cards, then the open
    // ones not among them.
    protected void HandInOrder(int i, array<string> cards)
    {
        cards.Clear();
        FaceDownAt(i, cards);
        array<string> open = new array<string>();
        FaceUpAt(i, open);
        for (int k = 0; k < open.Count(); k++)
        {
            if (cards.Find(open[k]) < 0)
                cards.Insert(open[k]);
        }
    }

    // A seat's own half: its hand with the look of every card.
    protected void OwnHand(int i, OZG_GPrivate v)
    {
        array<string> cards = new array<string>();
        HandInOrder(i, cards);
        for (int h = 0; h < cards.Count(); h++)
        {
            v.Held.Insert(cards[h]);
            v.HeldLooks.Insert(LookOf(cards[h]));
        }
    }

    // The fan's cards: the hand as the window shows it.
    override void FanCards(int seat, array<string> cards, array<int> looks)
    {
        cards.Clear();
        looks.Clear();
        int i = IndexOfSeatNo(seat);
        if (i < 0)
            return;
        HandInOrder(i, cards);
        for (int h = 0; h < cards.Count(); h++)
            looks.Insert(LookOf(cards[h]));
    }

    static string PublicText(OZG_GPublic v)
    {
        string text;
        string err;
        JsonFileLoader<OZG_GPublic>.MakeData(v, text, err, false);
        return text;
    }

    static string PrivateText(OZG_GPrivate v)
    {
        string text;
        string err;
        JsonFileLoader<OZG_GPrivate>.MakeData(v, text, err, false);
        return text;
    }

    // Whose move it is, as everybody reads it.
    protected string WaitWords(array<int> awaited)
    {
        if (!awaited || awaited.Count() == 0)
            return "";
        return OZG_Words.W1("STR_OZG_G_ST_WAIT", OZG_Words.SeatArg(awaited[0]));
    }

    // A whole number out of a hint, as a list of numbers parted by commas.
    static void HintList(string hint, string key, array<int> into)
    {
        into.Clear();
        array<string> pairs = new array<string>();
        hint.Split(";", pairs);
        for (int i = 0; i < pairs.Count(); i++)
        {
            string pair = pairs[i];
            int eq = pair.IndexOf("=");
            if (eq <= 0)
                continue;
            if (pair.Substring(0, eq) != key)
                continue;
            string rest = pair.Substring(eq + 1, pair.Length() - eq - 1);
            array<string> nums = new array<string>();
            rest.Split(",", nums);
            for (int k = 0; k < nums.Count(); k++)
                into.Insert(nums[k].ToInt());
            return;
        }
    }

    static string ListText(array<int> nums)
    {
        string text = "";
        for (int i = 0; i < nums.Count(); i++)
        {
            if (i > 0)
                text = text + ",";
            text = text + nums[i].ToString();
        }
        return text;
    }
}
