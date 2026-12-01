// Where the cards of a line lie on the mat (game in the world design §5.6), in
// the mat's frame: X to the right, Y up, Z forward, metres. The mat is 0.50 x
// 0.35, its surface 0.004 high; the deck lies at (+0.12, 0) turned 10 degrees.
class OZG_ShowCards
{
    static const float MAT_TOP = 0.004;
    static const float HALF_THICK = 0.00015;
    // A pile: one card drawn for every two, a millimetre apart.
    static const float PILE_STEP = 0.001;
    static const float DECK_X = 0.12;
    static const float DECK_YAW = 10.0;
    static const float DISCARD_X = -0.20;
    static const float DISCARD_Z = 0.05;
    static const float DISCARD_YAW = 80.0;
    // The trick: each card this far towards the seat that laid it.
    static const float TRICK_OUT = 0.05;
    // A seat's open cards: a row this far out, the cards this far apart.
    static const float OPEN_OUT = 0.12;
    static const float OPEN_APART = 0.02;

    // Whether the line draws a pile where the mat's deck lies: the deck block
    // is hidden while it does.
    static bool HidesDeck(int kind, OZG_WorldLine line)
    {
        if (kind == OZG_WorldKind.DURAK)
            return true;
        if (kind != OZG_WorldKind.TABLE)
            return false;
        // a later game: when one of its zones is the stock
        Dirs(line);
        for (int z = 0; z < 8; z++)
        {
            int id = line.Take(3);
            if (id <= OZG_WorldLine.ZONE_END)
                return false;
            if (id == OZG_WorldLine.ZONE_STOCK)
                return true;
            int n = line.Take(5);
            for (int k = 0; k < n; k++)
            {
                line.Take(10);
                line.Take(4);
            }
            line.Take(6);
            line.Take(4);
        }
        return false;
    }

    static void Lay(int kind, OZG_WorldLine line, array<ref OZG_ShowThing> into)
    {
        if (kind == OZG_WorldKind.DURAK)
            Durak(line, into);
        else if (kind == OZG_WorldKind.TABLE)
            Table(line, into);
    }

    // ---- one card --------------------------------------------------------------

    // A card lying on the mat at `at` (its middle on the surface), turned
    // `yawDeg`, face up or down, its top along the mat's +Z. Face up is the
    // model's +Z looking up: the turn read off card.py's words ("its face
    // towards -Z") laid the faces down (seen on the stand, 2026-12-01).
    static OZG_ShowThing Card(int code, vector at, float yawDeg, bool faceUp)
    {
        int face = code % 64;
        int look = code / 64;
        if (face == OZG_Cards.NO_FACE || code < 0)
            return null;
        if (face == OZG_Cards.BACK_FACE)
            faceUp = false;
        OZG_ShowThing t = new OZG_ShowThing();
        t.Item = "OZG_Card_Base";
        t.Back = OZG_Decks.CardBackAt(look);
        if (t.Back == "")
            t.Back = OZG_Decks.CardBackAt(0);
        string name = OZG_Cards.FaceOfCode(face);
        if (faceUp && name != "")
        {
            t.Face = OZG_Decks.CardFaceAt(look, name);
            if (t.Face == "")
                t.Face = OZG_Decks.CardFaceAt(0, name);
            t.AX = Vector(-1, 0, 0);
            t.AY = Vector(0, 0, 1);
            t.AZ = Vector(0, 1, 0);
        }
        else
        {
            t.AX = Vector(1, 0, 0);
            t.AY = Vector(0, 0, 1);
            t.AZ = Vector(0, -1, 0);
        }
        t.Turn(yawDeg);
        t.Pos = at + Vector(0, MAT_TOP + HALF_THICK, 0);
        return t;
    }

    protected static void Put(array<ref OZG_ShowThing> into, OZG_ShowThing t)
    {
        if (t)
            into.Insert(t);
    }

    // `count` cards face down in a look, one drawn for every two.
    protected static void Pile(array<ref OZG_ShowThing> into, int count, int look, vector at, float yawDeg, float under)
    {
        int drawn = (count + 1) / 2;
        for (int k = 0; k < drawn; k++)
        {
            vector up = Vector(0, under + PILE_STEP * k, 0);
            Put(into, Card(OZG_WorldLine.BackCode(look), at + up, yawDeg, false));
        }
    }

    // ---- seats -----------------------------------------------------------------

    protected static void Dirs(OZG_WorldLine line, array<int> into = null)
    {
        for (int s = 0; s < OZG_WorldLine.SEATS; s++)
        {
            int dir = line.Take(6);
            if (into)
                into.Insert(dir);
        }
    }

    protected static vector Toward(int dir)
    {
        float r = dir * 5.625 * Math.DEG2RAD;
        return Vector(Math.Sin(r), 0, Math.Cos(r));
    }

    // A seat's open cards: a row across its direction, in front of it.
    protected static void OpenHands(OZG_WorldLine line, array<int> dirs, array<ref OZG_ShowThing> into)
    {
        for (int guard = 0; guard < OZG_WorldLine.SEATS; guard++)
        {
            int seat = line.Take(4);
            if (seat < 0 || seat == OZG_WorldLine.SEAT_END)
                return;
            int n = line.Take(5);
            int dir = OZG_WorldLine.NO_DIR;
            if (seat < dirs.Count())
                dir = dirs[seat];
            vector outward = Toward(dir);
            vector across = Vector(outward[2], 0, -outward[0]);
            float yaw = dir * 5.625 + 180.0;
            for (int k = 0; k < n; k++)
            {
                int code = line.Take(10);
                if (dir == OZG_WorldLine.NO_DIR)
                    continue;
                int row = k / 7;
                int inRow = k % 7;
                int inThisRow = n - row * 7;
                if (inThisRow > 7)
                    inThisRow = 7;
                float shift = (inRow - (inThisRow - 1) * 0.5) * OPEN_APART;
                vector at = outward * (OPEN_OUT - 0.03 * row) + across * shift;
                at = at + Vector(0, 0.0003 * k, 0);
                Put(into, Card(code, at, yaw, true));
            }
        }
    }

    // ---- durak ------------------------------------------------------------------

    protected static void Durak(OZG_WorldLine line, array<ref OZG_ShowThing> into)
    {
        array<int> dirs = new array<int>();
        Dirs(line, dirs);
        int stock = line.Take(6);
        int topLook = line.Take(4);
        int trump = line.Take(10);
        int discard = line.Take(6);
        if (topLook == 15)
            topLook = 0;
        vector deckAt = Vector(DECK_X, 0, 0);
        // The trump lies under the stock, crosswise, and sticks out of it.
        if (stock > 0)
        {
            Put(into, Card(trump, Vector(DECK_X - 0.02, 0, 0), DECK_YAW + 90.0, true));
            Pile(into, stock - 1, topLook, deckAt, DECK_YAW, 0.0006);
        }
        Pile(into, discard, topLook, Vector(DISCARD_X, 0, DISCARD_Z), DISCARD_YAW, 0.0);
        array<int> attacks = new array<int>();
        int i;
        for (i = 0; i < 6; i++)
            attacks.Insert(line.Take(10));
        for (i = 0; i < 6; i++)
        {
            int defence = line.Take(10);
            int col = i % 3;
            float x = -0.08 + 0.065 * col;
            float z = 0.055;
            if (i >= 3)
                z = -0.055;
            vector at = Vector(x, 0, z);
            Put(into, Card(attacks[i], at, 0.0, true));
            Put(into, Card(defence, at + Vector(0.008, 0.0004, 0.012), 15.0, true));
        }
        OpenHands(line, dirs, into);
    }

    // ---- the later card games ---------------------------------------------------

    protected static void Table(OZG_WorldLine line, array<ref OZG_ShowThing> into)
    {
        array<int> dirs = new array<int>();
        Dirs(line, dirs);
        for (int z = 0; z < 8; z++)
        {
            int id = line.Take(3);
            if (id <= OZG_WorldLine.ZONE_END)
                break;
            int n = line.Take(5);
            array<int> cards = new array<int>();
            array<int> by = new array<int>();
            for (int k = 0; k < n; k++)
            {
                cards.Insert(line.Take(10));
                by.Insert(line.Take(4));
            }
            int backs = line.Take(6);
            int backLook = line.Take(4);
            Zone(id, cards, by, backs, backLook, dirs, into);
        }
        OpenHands(line, dirs, into);
    }

    protected static void Zone(int id, array<int> cards, array<int> by, int backs, int backLook, array<int> dirs, array<ref OZG_ShowThing> into)
    {
        int k;
        if (id == OZG_WorldLine.ZONE_BOARD)
        {
            // hold'em's board: face up in a row
            for (k = 0; k < cards.Count(); k++)
                Put(into, Card(cards[k], Vector(-0.13 + 0.05 * k, 0, 0), 0.0, true));
            return;
        }
        if (id == OZG_WorldLine.ZONE_TALON)
        {
            // its open cards, then its backs, side by side
            for (k = 0; k < cards.Count(); k++)
                Put(into, Card(cards[k], Vector(-0.05 + 0.02 * k, 0.0003 * k, 0.11), 0.0, true));
            int opened = cards.Count();
            for (k = 0; k < backs; k++)
            {
                int at = opened + k;
                Put(into, Card(OZG_WorldLine.BackCode(backLook), Vector(-0.05 + 0.02 * at, 0.0003 * at, 0.11), 0.0, false));
            }
            return;
        }
        if (id == OZG_WorldLine.ZONE_TRICK)
        {
            // each card a little towards the seat that laid it
            for (k = 0; k < cards.Count(); k++)
            {
                int seat = OZG_WorldLine.SEAT_END;
                if (k < by.Count())
                    seat = by[k];
                int dir = OZG_WorldLine.NO_DIR;
                if (seat < dirs.Count())
                    dir = dirs[seat];
                vector spot = Vector(-0.03 + 0.03 * k, 0, 0);
                float yaw = 10.0 * k;
                if (dir != OZG_WorldLine.NO_DIR)
                {
                    spot = Toward(dir) * TRICK_OUT;
                    yaw = dir * 5.625 + 10.0 * k;
                }
                Put(into, Card(cards[k], spot + Vector(0, 0.0004 * k, 0), yaw, true));
            }
            return;
        }
        if (id == OZG_WorldLine.ZONE_PILE)
        {
            Pile(into, backs, backLook, Vector(DISCARD_X, 0, DISCARD_Z), DISCARD_YAW, 0.0);
            return;
        }
        if (id == OZG_WorldLine.ZONE_STOCK)
            Pile(into, backs, backLook, Vector(DECK_X, 0, 0), DECK_YAW, 0.0);
    }
}
