// What travels between the server and a client, through the core's service
// pair (service "games"). Every body is JSON.
//
// A VIEW IS THREE TEXTS IN ONE BODY, joined by a line feed: the session's head
// (OZG_WView), the game's public half and the game's own half for that client.
// The halves are the game's JSON as it made it; nesting them inside the head
// as strings would escape every quote. Compact JSON holds no raw line feed, so
// the cut is safe (OZG_Text.Cut3).

// What a client asks for: one shape for every op, the fields an op does not
// use stay empty.
class OZG_WAsk
{
    string PlaceId;
    int    SeatNo;
    string Move;
    string How;
    string OptId;
    string OptValue;
    int    PoseNo;
    // A sleight (card sharp's design §9): the card of the player's pockets it
    // takes, by its item's network id ("<low>.<high>", OZG_Keys); the server
    // checks the item is his.
    string CardKey;
    // The dealer's three, in the deal itself: "in=<key>,..;out=<key>|*,..;
    // pick=<key>,.." -- cards of his pockets into the deck, cards out of it
    // (a key he reads, or * for any), cards he reads dealt to him first.
    string Stack;

    void OZG_WAsk()
    {
        SeatNo = -1;
    }
}

// The parts of the table a shake moves (card sharp's design §6.1): a seat's
// hand, the discards, the stock (the design's "deck"). The server names them
// in a `shake`, the window draws its cards under them.
class OZG_Regions
{
    static const string STOCK = "stock";
    static const string DISCARDS = "discards";

    static string OfSeat(int seat)
    {
        return "seat" + seat.ToString();
    }
}

// An item's network id as a text both sides read the same: the key a client
// names a card by in a sleight, and the server finds it by.
// A sleight on the board seen (boards and dice design §9.1): told at once to
// whoever has the window open on the place.
class OZG_WBoardSaw
{
    string PlaceId;
    int    SeatNo;
    string Kind;
    string A;
    string B;
}

// A die swapped at a dice game (boards and dice design §9.2), told to the one who did it
// and to each player who noticed: whose can, the looks of the die that went in and of the
// one that came out, which of the can's dice it is (its place, from 0), and 1 for a player
// who noticed (0: the one who did it). The window plays it: a die flies into the can.
class OZG_WDiceSaw
{
    string PlaceId;
    int    SeatNo;
    string InLook;
    string OutLook;
    int    Place;
    int    Noticed;

    void OZG_WDiceSaw()
    {
        SeatNo = -1;
        Place = -1;
    }
}

class OZG_Keys
{
    static string Of(Object thing)
    {
        if (!thing)
            return "";
        int low;
        int high;
        thing.GetNetworkID(low, high);
        return low.ToString() + "." + high.ToString();
    }

    static Object Find(string key)
    {
        int dot = key.IndexOf(".");
        if (dot <= 0)
            return null;
        string low = key.Substring(0, dot);
        string high = key.Substring(dot + 1, key.Length() - dot - 1);
        if (low == "" || high == "")
            return null;
        return GetGame().GetObjectByNetworkId(low.ToInt(), high.ToInt());
    }

    // The face a die is drawn on where nothing says which (a list of dice to choose from:
    // a die is never drawn as a blank square). One of six by the die's key and `salt`, a
    // number the window takes once when it opens: the face stays while the window is open
    // and is another the next time. Dice whose keys are neighbours get faces that have
    // nothing to do with each other (a plain sum of the key's bytes gave 1, 2, 3, 4, 5).
    static int FaceOf(string key, int salt)
    {
        int h = salt % 1000003;
        if (h < 0)
            h = -h;
        int n = key.Length();
        for (int i = 0; i < n; i++)
        {
            string ch = key.Substring(i, 1);
            int code = ch.ToAscii();
            h = (h * 131 + code * 7919) % 1000003;
            if (h < 0)
                h = -h;
        }
        int low = h % 1009;
        int high = h / 1009 + 7;
        int mixed = low * high;
        low = mixed % 997;
        high = mixed / 997 + 3;
        mixed = low * high + h % 13;
        return 1 + mixed % 6;
    }
}

// A card of the deck the dealer reads, told to him before a deal (card
// sharp's design §6.5): its key, to be named in the stack, its face, the look
// of its back and its sign.
class OZG_WDeckCard
{
    string Key;
    string Face;
    int    Look;
    int    Sign;

    static OZG_WDeckCard Make(string key, string face, int look, int sign)
    {
        OZG_WDeckCard c = new OZG_WDeckCard();
        c.Key = key;
        c.Face = face;
        c.Look = look;
        c.Sign = sign;
        return c;
    }
}

// A card drawn out of the deck by chance for the dealer (OZG_Const.OP_DECK_DRAW):
// the place, and the card -- its key, to be named in the stack, its face and the
// look of its back. Told to him alone.
class OZG_WDrawn
{
    string PlaceId;
    string Key;
    string Face;
    int    Look;
}

// What the one who did a sleight is told (card sharp's design §6.1, §9): the
// kind, the card that came into his hand and the cards that went out of it,
// by their names in the game, and the sound to play for him. Never sent to
// anybody else.
class OZG_WSleight
{
    string PlaceId;
    int    Rev;
    string Kind;
    string CameIn;
    string WentOut;
    string SoundName;
}

// One seat as a client sees it.
class OZG_WSeat
{
    int    No;
    int    Kind;
    int    St;
    string Name;
    float  X;
    float  Y;
    float  Z;
    float  Yaw;
    int    PoseNo;
    // A game played for stakes (stakes-and-games design §3): the chips of
    // the player on this seat now, and what he brought in; -1 otherwise.
    int    Chips;
    int    BroughtIn;

    void OZG_WSeat()
    {
        Chips = -1;
        BroughtIn = -1;
    }
}

// A card this client's player reads (design §4.4): the player knows its mark,
// and with it the face. Where it lies back up for that player -- `CardName`
// empty -- in the hand of the seat `Seat`, or on top of the stock (`Seat` -1):
// the look says which back of that hand it is drawn on; the face is what the
// player knows; the sign is the fault they see in the back. Where it lies face
// up -- `CardName` the card's name, `Seat` -2 -- in the player's own hand, in
// a hand laid open, on the table, the trump under the stock.
class OZG_WRead
{
    int    Seat;
    int    Look;
    string CardName;
    string Face;
    int    Sign;

    static OZG_WRead MakeBack(int seat, int look, string face, int sign)
    {
        OZG_WRead r = new OZG_WRead();
        r.Seat = seat;
        r.Look = look;
        r.CardName = "";
        r.Face = face;
        r.Sign = sign;
        return r;
    }

    static OZG_WRead MakeFace(string card, int look, string face, int sign)
    {
        OZG_WRead r = new OZG_WRead();
        r.Seat = -2;
        r.Look = look;
        r.CardName = card;
        r.Face = face;
        r.Sign = sign;
        return r;
    }
}

// A card this client's player notices and does not read (card sharp's design
// §4.5): the sign he sees on it, and where. On a back -- `CardName` empty --
// in the hand of the seat `Seat`, or on top of the stock (`Seat` -1), on a
// back of the look `Look`; nothing says which card it is. On a face --
// `CardName` the card's name, which the player sees anyway, `Seat` -2 -- that
// card wherever it lies face up for him: in his own hand, on the table, the
// trump under the stock; `Look` gives the style of its face.
class OZG_WNotice
{
    int    Seat;
    int    Look;
    string CardName;
    int    Sign;

    static OZG_WNotice MakeBack(int seat, int look, int sign)
    {
        OZG_WNotice n = new OZG_WNotice();
        n.Seat = seat;
        n.Look = look;
        n.CardName = "";
        n.Sign = sign;
        return n;
    }

    static OZG_WNotice MakeFace(string card, int look, int sign)
    {
        OZG_WNotice n = new OZG_WNotice();
        n.Seat = -2;
        n.Look = look;
        n.CardName = card;
        n.Sign = sign;
        return n;
    }
}

// The head of a view.
class OZG_WView
{
    string PlaceId;
    int    Rev;
    int    St;
    // the deals this place has seen: another number, another game
    int    DealNo;
    string Style;
    string GameId;
    ref array<string> OptIds;
    ref array<string> OptVals;
    int    Mine;        // this client's seat here, -1 for a watcher
    int    HostSeat;    // -1 when the host holds no seat
    string HostName;
    int    IsHost;      // 1 when this client is the host
    int    HostFree;    // 1 when the role may be taken
    // Who deals the next deal by the game's rules (OZG_Session.NextDealer,
    // the owner's word of 2026-11-30); -1 while a deal is played, when none
    // can be made, and for a game that names no dealer (the host starts it).
    int    DealerSeat;
    // Between two deals of a game of many: OZG_Const.GO_*; for the one who
    // deals the next, and for nobody else, the seconds before it comes by
    // itself (0: it does not now).
    int    GoesOn;
    int    NextIn;
    int    Mode;
    int    Kind;
    ref array<ref OZG_WSeat> Seats;
    ref array<int> Dealt;
    ref array<string> Log;
    string Note;        // a key said once: why the lobby is empty
    string Hint;        // what the game that ended said (OZG_Game.Outcome)
    int    MarkSeconds;
    float  Reach;
    // What this client's player reads (design §4.4); empty for a watcher and
    // for a seat that reads nothing. Made apart for every player.
    ref array<ref OZG_WRead> Reads;
    // What this client's player notices (design §4.5); empty as the reads.
    ref array<ref OZG_WNotice> Notices;
    // Sleights (card sharp's design §6): how many this player did in this
    // deal, and how many he may; SleightsMost 0 when he may do none now (a
    // watcher, a seat not dealt in, Cheating 0). For the dealer between deals:
    // how many cards he may choose for his hand, and the cards of the deck he
    // reads (§6.5).
    int    SleightsUsed;
    int    SleightsMost;
    int    PicksMost;
    ref array<ref OZG_WDeckCard> DeckReads;
    // The kinds of sleight this game takes (OZG_Game.SleightKinds), joined by
    // commas: the window offers those alone (preferans and bridge the swap).
    string SleightKinds;
    // For the dealer between deals: the cards drawn out of the deck by chance
    // for him (OP_DECK_DRAW), kept until his deal -- what the window plans
    // into his pockets, face up, also after it was shut and opened again.
    ref array<ref OZG_WDeckCard> Drawn;
    // What this player may do with his own hand now (show-hand design):
    // OZG_Const.HAND_NOTHING, HAND_MAY_OPEN or HAND_MAY_CLOSE; nothing for a
    // watcher. Made apart for every player, as the reads.
    int    ShowHand;
    // Stakes (stakes-and-games design §3): 1 when the game plays for them;
    // this player's own chips and what he brought in; 1 when he asked for
    // chips and waits; for the host alone, the requests waiting: who, his
    // name, the seat he asked for (-1: chips for the seat he holds).
    int    Stakes;
    int    MyChips;
    int    MyIn;
    int    AskedChips;
    ref array<string> ReqUids;
    ref array<string> ReqNames;
    ref array<int> ReqSeats;
    // The games this server offers, for the host to pick from.
    ref array<string> GameIds;
    // The board's and the can's window (boards and dice design §7, the canvas's boards):
    // the set's look ("classic", "stalker"); the look of each piece it holds,
    // "<face>=<look>" a piece, ";" between (a piece of another set is drawn in its own:
    // §3.2); whether this player may do a sleight on the board now and in how many
    // seconds the next one may be done (§9.1); the seats whose player has the window
    // open and is near (the other player's plate says whether he watches).
    string SetLook;
    string PieceLooks;
    int    BoardSleights;
    int    BoardWait;
    ref array<int> Looking;
    // The dice games' swap (design §9.2; the canvas's panel "Підміна кістки"): the swaps
    // this player has left in this game and how many a game allows; 1 when he may swap
    // now; the dice he carries and does not throw (keys), with the load he knows on each
    // (its face and how heavy, 0 for none known); the dice his seat throws now, each by its
    // place among his dice (thousand throws again only the dice left on the table), with
    // the load he knows on it. The seats that throw their own dice (the rest the host's).
    int    DiceSwapsLeft;
    int    DiceSwapsMost;
    int    DiceSwapNow;
    ref array<string> PocketDice;
    ref array<string> PocketLooks;
    ref array<int> PocketLoads;
    ref array<int> PocketSteps;
    ref array<int> MyDicePlaces;
    ref array<int> MyDiceLoads;
    ref array<int> MyDiceSteps;
    ref array<int> OwnDiceSeats;
    // The look of every die each seat throws ("<seat>=white,white,red"): a die swapped in
    // shows in its own look to everybody.
    ref array<string> SeatDiceLooks;
    // The look each die had when its seat threw it last, the same way ("<seat>=white,,red":
    // "" a die not thrown yet): the dice a seat threw stay on the felt as they were thrown,
    // whatever is swapped into the set after.
    ref array<string> ThrownDiceLooks;
    // What this player knows of every die a seat throws, a number a die the same way
    // ("<seat>=0,63,100"): the face a load he knows is on times ten plus how heavy (1 to
    // 3), and 100 more for a die he saw slipped into the can (design §9.2). SeatDiceMarks:
    // the dice the seat throws now; ThrownDiceMarks: the dice as it threw them last.
    ref array<string> SeatDiceMarks;
    ref array<string> ThrownDiceMarks;
    // The can each seat throws from ("<seat>=classic", "<seat>=stalker"): its own, or the
    // one of the set laid out.
    ref array<string> SeatCanLooks;
    // The window "Банка й кості" (design §8; the canvas's board): how many dice the game
    // throws; 1 when this player may choose his can now (before a deal) and 1 when he may
    // choose his dice now (before a deal, or before his own throw). The cans he may throw
    // from: a key each ("host": the one laid out; else the can's item), its look, 1 for
    // the one chosen or in play. Their dice, in the slots' order: whose can (its place in
    // the list), the die's key, its look as he may see it, what he knows of it (a mark as
    // in SeatDiceMarks) and 1 for a die of his throw.
    int    PickNeed;
    int    PickCanNow;
    int    PickDiceNow;
    ref array<string> PickCanKeys;
    ref array<string> PickCanLooks;
    ref array<int> PickCanOn;
    ref array<int> PickDieCan;
    ref array<string> PickDieKeys;
    ref array<string> PickDieLooks;
    ref array<int> PickDieMarks;
    ref array<int> PickDieOn;

    void OZG_WView()
    {
        SeatDiceMarks = new array<string>();
        ThrownDiceMarks = new array<string>();
        SeatCanLooks = new array<string>();
        PickCanKeys = new array<string>();
        PickCanLooks = new array<string>();
        PickCanOn = new array<int>();
        PickDieCan = new array<int>();
        PickDieKeys = new array<string>();
        PickDieLooks = new array<string>();
        PickDieMarks = new array<int>();
        PickDieOn = new array<int>();
        Looking = new array<int>();
        PocketDice = new array<string>();
        PocketLooks = new array<string>();
        SeatDiceLooks = new array<string>();
        ThrownDiceLooks = new array<string>();
        PocketLoads = new array<int>();
        PocketSteps = new array<int>();
        MyDicePlaces = new array<int>();
        MyDiceLoads = new array<int>();
        MyDiceSteps = new array<int>();
        OwnDiceSeats = new array<int>();
        OptIds = new array<string>();
        OptVals = new array<string>();
        Seats = new array<ref OZG_WSeat>();
        Dealt = new array<int>();
        Log = new array<string>();
        Reads = new array<ref OZG_WRead>();
        Notices = new array<ref OZG_WNotice>();
        DeckReads = new array<ref OZG_WDeckCard>();
        Drawn = new array<ref OZG_WDeckCard>();
        ReqUids = new array<string>();
        ReqNames = new array<string>();
        ReqSeats = new array<int>();
        GameIds = new array<string>();
        Mine = -1;
        HostSeat = -1;
        DealerSeat = -1;
    }
}

// Why a place closed for a client.
class OZG_WClosed
{
    string PlaceId;
    string Why;
}

// Where this client holds a seat, if anywhere.
class OZG_WMine
{
    string PlaceId;
    int    SeatNo;

    void OZG_WMine()
    {
        SeatNo = -1;
    }
}

// What a client is told when its player saw a sleight (card sharp's design
// §6.1, §9): where the cards changed, as a region of the window
// (OZG_GameMenu.RegionOfSeat(n), "discards", "stock"), and the sound to play
// for him alone (a name of OZG_SoundIds, "" for none).
class OZG_WShake
{
    string PlaceId;
    string RegionName;
    string SoundName;
}

class OZG_Text
{
    static const string CUT = "\n";

    // Which form of a counted word goes with `n`, as the string keys end: "1" (1 кістка,
    // 21 ...), "2" (2 to 4 кістки, 22 ...) or "5" (5 кісток, 11 to 14, 0 ...).
    static string CountForm(int n)
    {
        int ten = n % 10;
        int hundred = n % 100;
        bool teens = hundred >= 11 && hundred <= 14;
        if (ten == 1 && !teens)
            return "1";
        if (ten >= 2 && ten <= 4 && !teens)
            return "2";
        return "5";
    }

    static string Join3(string a, string b, string c)
    {
        string s = a + CUT;
        s = s + b + CUT;
        s = s + c;
        return s;
    }

    // Three texts out of one body. string.Split would drop an empty half, and
    // a watcher's own half is empty.
    static bool Cut3(string body, out string a, out string b, out string c)
    {
        a = "";
        b = "";
        c = "";
        int first = body.IndexOf(CUT);
        if (first < 0)
        {
            a = body;
            return false;
        }
        a = body.Substring(0, first);
        string rest = body.Substring(first + 1, body.Length() - first - 1);
        int second = rest.IndexOf(CUT);
        if (second < 0)
        {
            b = rest;
            return false;
        }
        b = rest.Substring(0, second);
        c = rest.Substring(second + 1, rest.Length() - second - 1);
        return true;
    }

    // A text cut into strings of at most `bytes` bytes, never inside a
    // character: the session file's wall is the loader's 1023 bytes a string.
    static void Parts(string text, int bytes, array<string> into)
    {
        into.Clear();
        int at = 0;
        int total = text.Length();
        while (at < total)
        {
            int take = bytes;
            if (at + take > total)
                take = total - at;
            // A UTF-8 continuation byte is 10xxxxxx: step back to a lead byte.
            while (take > 1 && at + take < total)
            {
                string edge = text.Substring(at + take, 1);
                int code = edge.ToAscii();
                if (code < 0)
                    code = code + 256;
                bool inside = code >= 128 && code < 192;
                if (!inside)
                    break;
                take--;
            }
            into.Insert(text.Substring(at, take));
            at = at + take;
        }
    }

    // A text split on `sep`, empty parts kept. string.Split hands back no part
    // longer than 8191 bytes, as Substring does (measured 2026-11-26: two
    // parts of 9000 bytes came back as 8191 each; 3000 parts of 10 bytes out
    // of 33 KB came back whole), and drops empty ones. Here each piece is
    // taken with Substring from an offset: a long text of short pieces is
    // safe; a piece of its own over 8191 bytes is not, so a long list inside
    // a record is read in place (SplitSpan, FieldSpan).
    static void SplitLong(string text, string sep, array<string> into)
    {
        SplitSpan(text, 0, text.Length(), sep, into);
    }

    // The pieces of `text` from `from` up to `to` (not included), split on
    // `sep`.
    static void SplitSpan(string text, int from, int to, string sep, array<string> into)
    {
        into.Clear();
        int step = sep.Length();
        int at = from;
        while (at <= to)
        {
            int next = text.IndexOfFrom(at, sep);
            if (next < 0 || next > to)
            {
                into.Insert(text.Substring(at, to - at));
                return;
            }
            into.Insert(text.Substring(at, next - at));
            at = next + step;
        }
    }

    // Where the field `n` (from 0) of a record of fields joined by `sep`
    // begins and ends, without taking it out.
    static bool FieldSpan(string text, string sep, int n, out int from, out int to)
    {
        from = 0;
        to = 0;
        int at = 0;
        for (int i = 0; i < n; i++)
        {
            int next = text.IndexOfFrom(at, sep);
            if (next < 0)
                return false;
            at = next + sep.Length();
        }
        int end = text.IndexOfFrom(at, sep);
        if (end < 0)
            end = text.Length();
        from = at;
        to = end;
        return true;
    }

    // The pieces of the field `n` of a record (fields joined by `fieldSep`),
    // split on `sep`; nothing for a field written "-".
    static void FieldPieces(string text, string fieldSep, int n, string sep, array<string> into)
    {
        into.Clear();
        int from;
        int to;
        if (!FieldSpan(text, fieldSep, n, from, to))
            return;
        if (to - from == 1 && text.Get(from) == "-")
            return;
        if (to <= from)
            return;
        SplitSpan(text, from, to, sep, into);
    }

    static string JoinIds(array<string> ids)
    {
        string s = "";
        for (int i = 0; i < ids.Count(); i++)
        {
            if (i > 0)
                s = s + ",";
            s = s + ids[i];
        }
        return s;
    }

    static string Glue(array<string> parts)
    {
        string s = "";
        if (!parts)
            return s;
        for (int i = 0; i < parts.Count(); i++)
            s = s + parts[i];
        return s;
    }

    // A copy in capitals, Latin and Ukrainian: the stalkers' table writes its
    // title, names and buttons so, as the mock-up's CSS did. The engine's
    // ToUpper is left to the Latin letters (what it does with Cyrillic is not
    // measured); each Ukrainian letter is replaced whole -- two bytes for two,
    // and a lead byte never stands where a continuation byte does, so no
    // replacement can land inside another letter (OpenZone Research's
    // OZL_Text.Upper does the same). The small i becomes the Latin I, as the
    // series' strings write the capital (vanilla fonts lack the Cyrillic one).
    protected static ref array<string> s_Lower;
    protected static ref array<string> s_Upper;

    protected static void Pair(string lower, string upper)
    {
        s_Lower.Insert(lower);
        s_Upper.Insert(upper);
    }

    static string Upper(string s)
    {
        if (!s_Lower)
        {
            s_Lower = new array<string>();
            s_Upper = new array<string>();
            Pair("а", "А"); Pair("б", "Б"); Pair("в", "В"); Pair("г", "Г"); Pair("ґ", "Ґ");
            Pair("д", "Д"); Pair("е", "Е"); Pair("є", "Є"); Pair("ж", "Ж"); Pair("з", "З");
            Pair("и", "И"); Pair("і", "I"); Pair("ї", "Ї"); Pair("й", "Й"); Pair("к", "К");
            Pair("л", "Л"); Pair("м", "М"); Pair("н", "Н"); Pair("о", "О"); Pair("п", "П");
            Pair("р", "Р"); Pair("с", "С"); Pair("т", "Т"); Pair("у", "У"); Pair("ф", "Ф");
            Pair("х", "Х"); Pair("ц", "Ц"); Pair("ч", "Ч"); Pair("ш", "Ш"); Pair("щ", "Щ");
            Pair("ь", "Ь"); Pair("ю", "Ю"); Pair("я", "Я"); Pair("І", "I");
        }
        string t = s;
        t.ToUpper();
        for (int i = 0; i < s_Lower.Count(); i++)
            t.Replace(s_Lower[i], s_Upper[i]);
        return t;
    }

    // The first letter written big ("фул-хаус" -> "Фул-хаус"): a name that heads a line.
    static string UpperFirst(string s)
    {
        int n = s.LengthUtf8();
        if (n == 0)
            return s;
        string head = s.SubstringUtf8(0, 1);
        string rest = "";
        if (n > 1)
            rest = s.SubstringUtf8(1, n - 1);
        return Upper(head) + rest;
    }

    // The first letter written small ("Дама чирв" -> "дама чирв"): a name that stands
    // inside a sentence. A Ukrainian letter by the pairs above, a Latin one by ToLower.
    static string LowerFirst(string s)
    {
        int n = s.LengthUtf8();
        if (n == 0)
            return s;
        string head = s.SubstringUtf8(0, 1);
        string rest = "";
        if (n > 1)
            rest = s.SubstringUtf8(1, n - 1);
        if (head.Length() > 1)
        {
            Upper("");
            int at = s_Upper.Find(head);
            if (at >= 0)
                head = s_Lower[at];
        }
        else
        {
            head.ToLower();
        }
        return head + rest;
    }
}

// The card sharp's kit's window (boards and dice design §10): one card or die this
// player carries, and what he knows of it. A card: its face and deck look, 1 when he
// marked it, 2 when he reads another's mark; a die: its look (art/dice), the face it
// is loaded on and how heavy (1 to 3) when he knows it, 1 when he loaded it, 2 when
// another did. Where: "pocket", "deck", "can".
class OZG_WKitThing
{
    string Key;
    string Kind;
    string Face;
    string Look;
    string Where;
    int Mark;
    int LoadFace;
    int LoadStep;
    // the mark's sign when he knows it (where it lies in the back's pattern, OZG_MarkPlaces)
    int Sign;
}

// What the kit's window shows: the kit's uses left (-1: no kit carried) and the things;
// what was just done, as words.
class OZG_WKit
{
    int Uses;
    ref array<ref OZG_WKitThing> Things;
    string Said;
    string SaidKey;

    void OZG_WKit()
    {
        Uses = -1;
        Things = new array<ref OZG_WKitThing>();
    }
}
