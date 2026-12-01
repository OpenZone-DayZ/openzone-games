// The game in the world (game in the world design §5): what a place shows of
// its game -- the pieces on a board, the dice of the last throws, the cards on
// the mat -- as a line of small numbers the place carries in sixteen
// synchronised ints of 30 bits each. The server makes it from the game's
// public view, the text a watcher's window is sent, so the world shows nothing
// the window hides. Every client near the place draws it (OZG_WorldShow).

// What a line holds.
class OZG_WorldKind
{
    static const int NONE = 0;
    static const int CHESS = 1;
    static const int DRAUGHTS = 2;
    static const int CORNERS = 3;
    static const int NARDY = 4;
    static const int DICE = 5;
    static const int DICE_REST = 6;
    static const int DURAK = 7;
    static const int TABLE = 8;
    static const int MOST = 15;
}

// The numbers as a stream of small values, none split between two numbers.
// A writer puts values in turn; what does not fit is dropped and Full is set.
// A reader is handed the numbers and takes the values in the same order; past
// the end it is given -1.
class OZG_WorldLine
{
    static const int WORDS = 16;
    static const int BITS = 30;
    static const int WORD_MOST = 1073741823;

    // The board's letters, a code a letter (4 bits): chess's FEN letters,
    // the discs of draughts and corners.
    static const string CHESS_LETTERS = ".PNBRQKpnbrqk";
    static const string DISC_LETTERS = ".wWbB";
    // The faces a set's look is said for, a bit each (1: stalker).
    static const string LOOK_FACES = "wK wQ wR wB wN wP bK bQ bR bB bN bP wD bD Di";
    // A die's looks (OZG_BoardRead.DieLookOf), by their number in a line.
    static const string DIE_LOOKS = "white black red stalker stalker_black stalker_red";
    // Card zones of the later card games (OZG_GZone.Id), by their number.
    static const int ZONE_END = 0;
    static const int ZONE_BOARD = 1;
    static const int ZONE_TALON = 2;
    static const int ZONE_TRICK = 3;
    static const int ZONE_PILE = 4;
    static const int ZONE_STOCK = 5;
    // Seats: how many directions a line carries, and the end of a list.
    static const int SEATS = 8;
    static const int NO_DIR = 63;
    static const int SEAT_END = 15;
    // A square or a seat that is none.
    static const int NO_SQUARE = 127;

    ref array<int> Words;
    bool Full;
    protected int m_Word;
    protected int m_Bit;

    void OZG_WorldLine()
    {
        Words = new array<int>();
        for (int i = 0; i < WORDS; i++)
            Words.Insert(0);
    }

    void Put(int value, int bits)
    {
        if (Full)
            return;
        int most = (1 << bits) - 1;
        if (value < 0)
            value = 0;
        if (value > most)
            value = most;
        if (m_Bit + bits > BITS)
        {
            m_Word++;
            m_Bit = 0;
        }
        if (m_Word >= WORDS)
        {
            Full = true;
            return;
        }
        Words[m_Word] = Words[m_Word] | (value << m_Bit);
        m_Bit = m_Bit + bits;
    }

    // The reader: the numbers a place carries.
    void Read(array<int> words)
    {
        Words.Clear();
        for (int i = 0; i < WORDS; i++)
        {
            int w = 0;
            if (words && i < words.Count())
                w = words[i];
            Words.Insert(w);
        }
        m_Word = 0;
        m_Bit = 0;
        Full = false;
    }

    int Take(int bits)
    {
        if (m_Bit + bits > BITS)
        {
            m_Word++;
            m_Bit = 0;
        }
        if (m_Word >= WORDS)
            return -1;
        int most = (1 << bits) - 1;
        int value = (Words[m_Word] >> m_Bit) & most;
        m_Bit = m_Bit + bits;
        return value;
    }

    // ---- what a card and a die are in a line ------------------------------

    // A card face up: its look times 64 plus its face (OZG_Cards.FaceCode).
    static int CardCode(string card, int look)
    {
        if (look < 0 || look > 15)
            look = 0;
        return look * 64 + OZG_Cards.FaceCode(card);
    }

    // A card face down in a look.
    static int BackCode(int look)
    {
        if (look < 0 || look > 15)
            look = 0;
        return look * 64 + OZG_Cards.BACK_FACE;
    }

    // A die: its face (1..6, 0 for none) times 8 plus its look's number.
    static int DieCode(int face, string look)
    {
        if (face < 0 || face > 6)
            face = 0;
        return face * 8 + DieLookNo(look);
    }

    static int DieLookNo(string look)
    {
        array<string> looks = new array<string>();
        string all = DIE_LOOKS;
        all.Split(" ", looks);
        int at = looks.Find(look);
        if (at < 0)
            return 0;
        return at;
    }

    static string DieLookOfNo(int no)
    {
        array<string> looks = new array<string>();
        string all = DIE_LOOKS;
        all.Split(" ", looks);
        if (no < 0 || no >= looks.Count())
            return "white";
        return looks[no];
    }

    // The faces whose look a line says, in their order.
    static void LookFaces(array<string> into)
    {
        into.Clear();
        string all = LOOK_FACES;
        all.Split(" ", into);
    }

    // ---- the stand's text --------------------------------------------------

    static string Describe(int kind, array<int> words)
    {
        OZG_WorldLine line = new OZG_WorldLine();
        line.Read(words);
        string kindText = kind.ToString();
        string text = "kind=" + kindText;
        if (kind == OZG_WorldKind.CHESS || kind == OZG_WorldKind.DRAUGHTS || kind == OZG_WorldKind.CORNERS)
            return text + " " + line.DescribeBoard(kind);
        if (kind == OZG_WorldKind.NARDY)
            return text + " " + line.DescribeNardy();
        if (kind == OZG_WorldKind.DICE)
            return text + " " + line.DescribeDice();
        if (kind == OZG_WorldKind.DICE_REST)
            return text + " " + line.DescribeRest();
        if (kind == OZG_WorldKind.DURAK)
            return text + " " + line.DescribeDurak();
        if (kind == OZG_WorldKind.TABLE)
            return text + " " + line.DescribeTable();
        return text;
    }

    string DescribeBoard(int kind)
    {
        int looks = Take(15);
        string letters = CHESS_LETTERS;
        if (kind != OZG_WorldKind.CHESS)
            letters = DISC_LETTERS;
        string looksText = looks.ToString();
        string text = "looks=" + looksText + " ";
        for (int rank = 0; rank < 8; rank++)
        {
            if (rank > 0)
                text = text + "/";
            for (int file = 0; file < 8; file++)
            {
                int code = Take(4);
                if (code < 0 || code >= letters.Length())
                    code = 0;
                text = text + letters.Substring(code, 1);
            }
        }
        int from = Take(7);
        int to = Take(7);
        string fromText = from.ToString();
        string toText = to.ToString();
        return text + " last=" + fromText + "-" + toText;
    }

    string DescribeNardy()
    {
        int looks = Take(15);
        string looksText = looks.ToString();
        string text = "looks=" + looksText + " pts=";
        for (int i = 0; i < 24; i++)
        {
            int v = Take(5) - 15;
            if (i > 0)
                text = text + ",";
            text = text + v.ToString();
        }
        int bar0 = Take(4);
        int bar1 = Take(4);
        int off0 = Take(4);
        int off1 = Take(4);
        string bar0Text = bar0.ToString();
        string bar1Text = bar1.ToString();
        string off0Text = off0.ToString();
        string off1Text = off1.ToString();
        string barText = bar0Text + "," + bar1Text;
        string offText = off0Text + "," + off1Text;
        text = text + " bar=" + barText + " off=" + offText;
        int thrown = Take(1);
        int d0 = Take(6);
        int d1 = Take(6);
        string die0Text = DieText(d0);
        string die1Text = DieText(d1);
        string diceText = die0Text + " " + die1Text;
        string thrownText = thrown.ToString();
        return text + " thrown=" + thrownText + " dice=" + diceText;
    }

    string DescribeDice()
    {
        int seats = Take(3);
        string seatsText = seats.ToString();
        string text = "seats=" + seatsText;
        for (int s = 0; s < seats; s++)
        {
            int dir = Take(6);
            int n = Take(3);
            string dirText = dir.ToString();
            text = text + " | dir " + dirText + ":";
            for (int k = 0; k < n; k++)
            {
                int die = Take(6);
                text = text + " " + DieText(die);
            }
        }
        return text;
    }

    string DescribeRest()
    {
        int n = Take(3);
        string nText = n.ToString();
        string text = "dice=" + nText + ":";
        for (int k = 0; k < n; k++)
        {
            int die = Take(6);
            text = text + " " + DieText(die);
        }
        return text;
    }

    string DescribeDurak()
    {
        string text = "dirs=" + DescribeDirs();
        int stock = Take(6);
        int top = Take(4);
        int trump = Take(10);
        int discard = Take(6);
        string stockText = stock.ToString();
        string topText = top.ToString();
        text = text + " stock=" + stockText + "/" + topText + " trump=" + CardText(trump);
        string discardText = discard.ToString();
        text = text + " discard=" + discardText + " attack=";
        int i;
        for (i = 0; i < 6; i++)
        {
            int a = Take(10);
            text = text + CardText(a) + " ";
        }
        text = text + "defence=";
        for (i = 0; i < 6; i++)
        {
            int d = Take(10);
            text = text + CardText(d) + " ";
        }
        return text + "open=" + DescribeOpen();
    }

    string DescribeTable()
    {
        string text = "dirs=" + DescribeDirs();
        for (int z = 0; z < 8; z++)
        {
            int id = Take(3);
            if (id <= ZONE_END)
                break;
            int n = Take(5);
            string idText = id.ToString();
            text = text + " zone" + idText + ":";
            for (int k = 0; k < n; k++)
            {
                int card = Take(10);
                int by = Take(4);
                string byText = by.ToString();
                text = text + " " + CardText(card) + "@" + byText;
            }
            int backs = Take(6);
            int backLook = Take(4);
            string backsText = backs.ToString();
            string backLookText = backLook.ToString();
            text = text + " backs " + backsText + "/" + backLookText;
        }
        int dealt = Take(1);
        int suits = Take(3);
        string dealtText = dealt.ToString();
        string suitsText = suits.ToString();
        text = text + " dealt=" + dealtText + " suits=" + suitsText;
        text = text + " open=" + DescribeOpen();
        return text + " taken=" + DescribeTaken();
    }

    string DescribeTaken()
    {
        int look = Take(4);
        string text = "look " + look.ToString();
        for (int guard = 0; guard < SEATS; guard++)
        {
            int seat = Take(4);
            if (seat < 0 || seat == SEAT_END)
                break;
            int n = Take(4);
            string seatText = seat.ToString();
            string nText = n.ToString();
            text = text + " seat" + seatText + ":" + nText;
        }
        return text;
    }

    string DescribeDirs()
    {
        string text = "";
        for (int s = 0; s < SEATS; s++)
        {
            int dir = Take(6);
            if (s > 0)
                text = text + ",";
            text = text + dir.ToString();
        }
        return text;
    }

    string DescribeOpen()
    {
        string text = "";
        for (int guard = 0; guard < SEATS; guard++)
        {
            int seat = Take(4);
            if (seat < 0 || seat == SEAT_END)
                break;
            int n = Take(5);
            string seatText = seat.ToString();
            text = text + " seat" + seatText + ":";
            for (int k = 0; k < n; k++)
            {
                int card = Take(10);
                text = text + " " + CardText(card);
            }
        }
        return text;
    }

    static string CardText(int code)
    {
        if (code < 0)
            return "?";
        int face = code % 64;
        int look = code / 64;
        string lookText = look.ToString();
        if (face == OZG_Cards.NO_FACE)
            return "-";
        if (face == OZG_Cards.BACK_FACE)
            return "##/" + lookText;
        return OZG_Cards.FaceOfCode(face) + "/" + lookText;
    }

    static string DieText(int code)
    {
        if (code < 0)
            return "?";
        int face = code / 8;
        int look = code % 8;
        string faceText = face.ToString();
        return faceText + DieLookOfNo(look).Substring(0, 1);
    }
}

// What the session hands the writer: plain data, so that 3_Game needs nothing
// of the world.
class OZG_WorldIn
{
    string GameId;
    string SetKind;
    // The game's public view: the text a watcher's window is sent.
    string View;
    // By seat number: its direction from the place's middle in the place's
    // frame, 0..63 (5.625 degrees each); NO_DIR for none.
    ref array<int> SeatDirs;
    // The board's pieces' own looks ("<face>=<look>;..", OZG_BoardRead.LooksOf)
    // and the set's look.
    string PieceLooks;
    string SetLook;
    // By seat: the look each of its dice had when it threw it last, and the
    // face each shows now (0: not thrown), by the die's place.
    ref map<int, ref array<string>> ThrownLooks;
    ref map<int, ref array<int>> DiceFaces;
    // "A game is on": the looks of the dice in the can laid out.
    ref array<string> RestLooks;
    bool Rest;

    void OZG_WorldIn()
    {
        SeatDirs = new array<int>();
        ThrownLooks = new map<int, ref array<string>>();
        DiceFaces = new map<int, ref array<int>>();
        RestLooks = new array<string>();
    }

    int DirOf(int seat)
    {
        if (seat < 0 || seat >= SeatDirs.Count())
            return OZG_WorldLine.NO_DIR;
        return SeatDirs[seat];
    }

    // The look a seat's die at `place` had when thrown; the set's die look
    // when nothing says.
    string ThrownLook(int seat, int place)
    {
        array<string> looks;
        if (ThrownLooks.Find(seat, looks) && looks && place >= 0 && place < looks.Count())
        {
            if (looks[place] != "")
                return looks[place];
        }
        return SetDieLook();
    }

    string SetDieLook()
    {
        string own = LookOfFace("Di");
        if (own == "stalker")
            return "stalker";
        return "white";
    }

    // The look a face of the set is in: the piece's own, else the set's.
    string LookOfFace(string face)
    {
        string key = face + "=";
        int at = PieceLooks.IndexOf(key);
        if (at >= 0)
        {
            int from = at + key.Length();
            int end = PieceLooks.IndexOfFrom(from, ";");
            if (end < 0)
                end = PieceLooks.Length();
            string look = PieceLooks.Substring(from, end - from);
            look.ToLower();
            return look;
        }
        string setLook = SetLook;
        setLook.ToLower();
        if (setLook == "")
            return "classic";
        return setLook;
    }
}

// The server's writer: the line of a game's public view.
class OZG_WorldWrite
{
    static int Make(OZG_WorldIn w, OZG_WorldLine line)
    {
        if (!w || w.View == "" || w.View == "{}")
            return OZG_WorldKind.NONE;
        if (w.SetKind == OZG_Const.SET_BOARD)
            return Board(w, line);
        if (w.SetKind == OZG_Const.SET_DICE)
        {
            if (w.Rest)
                return Rest(w, line);
            return Dice(w, line);
        }
        if (w.Rest)
            return OZG_WorldKind.NONE;
        if (w.GameId == OZG_DurakConst.GAME_ID)
            return Durak(w, line);
        return Table(w, line);
    }

    // ---- boards --------------------------------------------------------------

    protected static int Looks(OZG_WorldIn w)
    {
        array<string> faces = new array<string>();
        OZG_WorldLine.LookFaces(faces);
        int mask = 0;
        for (int i = 0; i < faces.Count(); i++)
        {
            if (w.LookOfFace(faces[i]) == "stalker")
                mask = mask | (1 << i);
        }
        return mask;
    }

    protected static int Board(OZG_WorldIn w, OZG_WorldLine line)
    {
        OZG_BPublic v = new OZG_BPublic();
        string err;
        if (!JsonFileLoader<OZG_BPublic>.LoadData(w.View, v, err) || !v)
        {
            OZG_Log.Warn("world: a board's view did not read: " + err);
            return OZG_WorldKind.NONE;
        }
        if (w.GameId == OZG_NardyConst.LONG_ID || w.GameId == OZG_NardyConst.SHORT_ID)
            return Nardy(w, v, line);
        int kind = OZG_WorldKind.DRAUGHTS;
        string letters = OZG_WorldLine.DISC_LETTERS;
        if (w.GameId == OZG_ChessConst.GAME_ID)
        {
            kind = OZG_WorldKind.CHESS;
            letters = OZG_WorldLine.CHESS_LETTERS;
        }
        else if (w.GameId == OZG_CornersConst.GAME_ID)
        {
            kind = OZG_WorldKind.CORNERS;
        }
        if (v.Board.Length() < 64)
        {
            OZG_Log.Warn("world: a board of " + v.Board.Length().ToString() + " squares");
            return OZG_WorldKind.NONE;
        }
        line.Put(Looks(w), 15);
        for (int i = 0; i < 64; i++)
        {
            string c = v.Board.Substring(i, 1);
            int code = letters.IndexOf(c);
            if (code < 0)
                code = 0;
            line.Put(code, 4);
        }
        int from = OZG_WorldLine.NO_SQUARE;
        int to = OZG_WorldLine.NO_SQUARE;
        LastSquares(v.Last, from, to);
        line.Put(from, 7);
        line.Put(to, 7);
        return kind;
    }

    // The first and the last square a move names ("e2e4", "c3-d4", "c3:e5:g7").
    static void LastSquares(string move, out int from, out int to)
    {
        from = OZG_WorldLine.NO_SQUARE;
        to = OZG_WorldLine.NO_SQUARE;
        string files = "abcdefgh";
        string ranks = "12345678";
        int n = move.Length();
        for (int i = 0; i + 1 < n; i++)
        {
            int file = files.IndexOf(move.Substring(i, 1));
            int rank = ranks.IndexOf(move.Substring(i + 1, 1));
            if (file < 0 || rank < 0)
                continue;
            int sq = rank * 8 + file;
            if (from == OZG_WorldLine.NO_SQUARE)
                from = sq;
            to = sq;
        }
    }

    // ---- nardy ---------------------------------------------------------------

    protected static int Nardy(OZG_WorldIn w, OZG_BPublic v, OZG_WorldLine line)
    {
        array<string> parts = new array<string>();
        v.Points.Split("|", parts);
        if (parts.Count() < 3)
            return OZG_WorldKind.NONE;
        array<string> pts = new array<string>();
        parts[0].Split(",", pts);
        array<string> bar = new array<string>();
        parts[1].Split(",", bar);
        array<string> off = new array<string>();
        parts[2].Split(",", off);
        if (pts.Count() < 24 || bar.Count() < 2 || off.Count() < 2)
            return OZG_WorldKind.NONE;
        line.Put(Looks(w), 15);
        for (int i = 0; i < 24; i++)
        {
            int count = pts[i].ToInt();
            line.Put(count + 15, 5);
        }
        line.Put(bar[0].ToInt(), 4);
        line.Put(bar[1].ToInt(), 4);
        line.Put(off[0].ToInt(), 4);
        line.Put(off[1].ToInt(), 4);
        line.Put(v.Thrown, 1);
        array<int> faces = new array<int>();
        OZG_DiceText.Parse(v.Dice, faces);
        for (int k = 0; k < 2; k++)
        {
            int face = 0;
            if (k < faces.Count())
                face = faces[k];
            int seat = -1;
            if (k < v.DiceSeats.Count())
                seat = v.DiceSeats[k];
            int place = k;
            if (k < v.DiceAt.Count())
                place = v.DiceAt[k];
            string look = w.ThrownLook(seat, place);
            line.Put(OZG_WorldLine.DieCode(face, look), 6);
        }
        return OZG_WorldKind.NARDY;
    }

    // ---- dice ----------------------------------------------------------------

    protected static int Dice(OZG_WorldIn w, OZG_WorldLine line)
    {
        OZG_GPublic v = new OZG_GPublic();
        string err;
        if (!JsonFileLoader<OZG_GPublic>.LoadData(w.View, v, err) || !v)
        {
            OZG_Log.Warn("world: a view did not read: " + err);
            return OZG_WorldKind.NONE;
        }
        array<OZG_GSeat> thrown = new array<OZG_GSeat>();
        for (int i = 0; i < v.SeatList.Count() && thrown.Count() < 7; i++)
        {
            OZG_GSeat g = v.SeatList[i];
            if (g && g.Faces.Count() > 0)
                thrown.Insert(g);
        }
        line.Put(thrown.Count(), 3);
        for (int s = 0; s < thrown.Count(); s++)
        {
            OZG_GSeat t = thrown[s];
            line.Put(w.DirOf(t.SeatNo), 6);
            // A seat the window shows: every die it has, by its place -- the
            // last throw's and the ones kept from before.
            array<int> faces = new array<int>();
            array<int> places = new array<int>();
            array<int> row;
            if (w.DiceFaces.Find(t.SeatNo, row) && row)
            {
                for (int p = 0; p < row.Count(); p++)
                {
                    if (row[p] <= 0)
                        continue;
                    faces.Insert(row[p]);
                    places.Insert(p);
                }
            }
            if (faces.Count() == 0)
            {
                for (int k = 0; k < t.Faces.Count(); k++)
                {
                    faces.Insert(t.Faces[k].ToInt());
                    int at = k;
                    if (k < t.FacePlaces.Count())
                        at = t.FacePlaces[k];
                    places.Insert(at);
                }
            }
            int n = faces.Count();
            if (n > 5)
                n = 5;
            line.Put(n, 3);
            for (int d = 0; d < n; d++)
            {
                int place = places[d];
                string look = w.ThrownLook(t.SeatNo, place);
                line.Put(OZG_WorldLine.DieCode(faces[d], look), 6);
            }
        }
        return OZG_WorldKind.DICE;
    }

    // "A game is on": the can's dice beside it, the same faces all game long.
    protected static int Rest(OZG_WorldIn w, OZG_WorldLine line)
    {
        int n = w.RestLooks.Count();
        if (n > 5)
            n = 5;
        line.Put(n, 3);
        for (int k = 0; k < n; k++)
        {
            int face = 1 + (k * 7 + 3) % 6;
            line.Put(OZG_WorldLine.DieCode(face, w.RestLooks[k]), 6);
        }
        return OZG_WorldKind.DICE_REST;
    }

    // ---- cards ---------------------------------------------------------------

    protected static void Dirs(OZG_WorldIn w, OZG_WorldLine line)
    {
        for (int s = 0; s < OZG_WorldLine.SEATS; s++)
            line.Put(w.DirOf(s), 6);
    }

    protected static void Card(OZG_WorldLine line, string card, int look)
    {
        if (card == "")
        {
            line.Put(OZG_Cards.NO_FACE, 10);
            return;
        }
        line.Put(OZG_WorldLine.CardCode(card, look), 10);
    }

    protected static int Durak(OZG_WorldIn w, OZG_WorldLine line)
    {
        OZG_DurakPublic v = new OZG_DurakPublic();
        string err;
        if (!JsonFileLoader<OZG_DurakPublic>.LoadData(w.View, v, err) || !v)
        {
            OZG_Log.Warn("world: durak's view did not read: " + err);
            return OZG_WorldKind.NONE;
        }
        Dirs(w, line);
        line.Put(v.StockCount, 6);
        int top = v.StockTop;
        if (top < 0)
            top = 15;
        line.Put(top, 4);
        Card(line, v.TrumpCard, v.TrumpLook);
        line.Put(v.DiscardCount, 6);
        int i;
        for (i = 0; i < 6; i++)
        {
            string a = "";
            int aLook = 0;
            if (i < v.AttackCards.Count())
                a = v.AttackCards[i];
            if (i < v.AttackLooks.Count())
                aLook = v.AttackLooks[i];
            Card(line, a, aLook);
        }
        for (i = 0; i < 6; i++)
        {
            string d = "";
            int dLook = 0;
            if (i < v.DefenceCards.Count())
                d = v.DefenceCards[i];
            if (i < v.DefenceLooks.Count())
                dLook = v.DefenceLooks[i];
            Card(line, d, dLook);
        }
        for (i = 0; i < v.SeatList.Count(); i++)
        {
            OZG_DurakSeatPublic s = v.SeatList[i];
            if (!s || s.Faces.Count() == 0)
                continue;
            OpenHand(line, s.SeatNo, s.Faces, s.FaceLooks);
        }
        line.Put(OZG_WorldLine.SEAT_END, 4);
        return OZG_WorldKind.DURAK;
    }

    protected static void OpenHand(OZG_WorldLine line, int seat, array<string> faces, array<int> looks)
    {
        if (seat < 0 || seat >= OZG_WorldLine.SEAT_END)
            return;
        line.Put(seat, 4);
        int n = faces.Count();
        if (n > 31)
            n = 31;
        line.Put(n, 5);
        for (int k = 0; k < n; k++)
        {
            int look = 0;
            if (looks && k < looks.Count())
                look = looks[k];
            Card(line, faces[k], look);
        }
    }

    protected static int ZoneNo(string id)
    {
        if (id == "board")
            return OZG_WorldLine.ZONE_BOARD;
        if (id == "talon")
            return OZG_WorldLine.ZONE_TALON;
        if (id == "trick")
            return OZG_WorldLine.ZONE_TRICK;
        if (id == "discards" || id == "muck")
            return OZG_WorldLine.ZONE_PILE;
        if (id == "stock")
            return OZG_WorldLine.ZONE_STOCK;
        return OZG_WorldLine.ZONE_END;
    }

    protected static int Table(OZG_WorldIn w, OZG_WorldLine line)
    {
        OZG_GPublic v = new OZG_GPublic();
        string err;
        if (!JsonFileLoader<OZG_GPublic>.LoadData(w.View, v, err) || !v)
        {
            OZG_Log.Warn("world: a view did not read: " + err);
            return OZG_WorldKind.NONE;
        }
        Dirs(w, line);
        int i;
        for (i = 0; i < v.Zones.Count(); i++)
        {
            OZG_GZone z = v.Zones[i];
            if (!z)
                continue;
            int id = ZoneNo(z.Id);
            if (id == OZG_WorldLine.ZONE_END)
                continue;
            line.Put(id, 3);
            int n = z.Faces.Count();
            if (n > 31)
                n = 31;
            line.Put(n, 5);
            for (int k = 0; k < n; k++)
            {
                int look = 0;
                if (k < z.Looks.Count())
                    look = z.Looks[k];
                Card(line, z.Faces[k], look);
                int by = OZG_WorldLine.SEAT_END;
                if (k < z.By.Count() && z.By[k] >= 0 && z.By[k] < OZG_WorldLine.SEAT_END)
                    by = z.By[k];
                line.Put(by, 4);
            }
            line.Put(z.Backs, 6);
            line.Put(z.BackLook, 4);
        }
        line.Put(OZG_WorldLine.ZONE_END, 3);
        // A deck dealt out lies nowhere: the mat's deck block hides.
        line.Put(v.Dealt, 1);
        line.Put(SuitsLay(v), 3);
        for (i = 0; i < v.SeatList.Count(); i++)
        {
            OZG_GSeat g = v.SeatList[i];
            if (!g || g.Faces.Count() == 0)
                continue;
            OpenHand(line, g.SeatNo, g.Faces, g.FaceLooks);
        }
        line.Put(OZG_WorldLine.SEAT_END, 4);
        line.Put(TakenLook(v), 4);
        for (i = 0; i < v.SeatList.Count(); i++)
        {
            OZG_GSeat keeper = v.SeatList[i];
            if (!keeper || keeper.Taken <= 0 || keeper.SeatNo < 0 || keeper.SeatNo >= OZG_WorldLine.SEAT_END)
                continue;
            line.Put(keeper.SeatNo, 4);
            line.Put(keeper.Taken, 4);
        }
        line.Put(OZG_WorldLine.SEAT_END, 4);
        return OZG_WorldKind.TABLE;
    }

    // How open cards lie: 0 in a row; 1 in suit columns; 2 and on, in suit
    // columns with the trumps (OZG_Cards.SUITS, from 2) at the holder's right.
    protected static int SuitsLay(OZG_GPublic v)
    {
        if (v.Columns != 1)
            return 0;
        if (v.Trump.Length() != 1)
            return 1;
        string suits = OZG_Cards.SUITS;
        int trump = suits.IndexOf(v.Trump);
        if (trump < 0)
            return 1;
        return 2 + trump;
    }

    // The backs of the tricks kept: the look of a card held face down, or of
    // one on the table.
    protected static int TakenLook(OZG_GPublic v)
    {
        int i;
        for (i = 0; i < v.SeatList.Count(); i++)
        {
            OZG_GSeat g = v.SeatList[i];
            if (g && g.Backs.Count() > 0)
                return g.Backs[0];
        }
        for (i = 0; i < v.Zones.Count(); i++)
        {
            OZG_GZone z = v.Zones[i];
            if (z && z.Looks.Count() > 0)
                return z.Looks[0];
        }
        return 0;
    }
}
