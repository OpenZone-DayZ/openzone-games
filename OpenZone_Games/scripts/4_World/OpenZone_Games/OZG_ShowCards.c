// Where the cards of a line lie on the mat (game in the world design §5.6), in
// the place's frame: X to the right, Y up, Z forward, metres. The mat is 0.50 x
// 0.35, its surface 0.004 high. Its model has the deck block at (+0.12, 0)
// turned 10 degrees, and the model is drawn turned half round its vertical
// axis, so in the place's frame the block lies at (-0.12, 0): seen on the
// stand, 2026-12-01 -- hold'em's muck, laid at (-0.20, 0.05), lay beside the
// stub, and the board ran under it.
class OZG_ShowCards
{
    static const float MAT_TOP = 0.004;
    static const float HALF_THICK = 0.00015;
    // A pile: one card drawn for every two, two cards' thickness apart.
    static const float PILE_STEP = 0.0006;
    static const float DECK_X = -0.12;
    static const float DECK_YAW = 10.0;
    // The discards (durak's beaten cards, hold'em's muck) beside the deck, at
    // the mat's end, half a card over its edge (the owner, 2026-12-01), a
    // little off the long middle line, where the open cards of a seat at that
    // end lie.
    static const float DISCARD_X = -0.25;
    static const float DISCARD_Z = 0.09;
    static const float DISCARD_YAW = 80.0;
    // Hold'em's board from the stub on: its cards a few millimetres apart,
    // a little over one another when five would not fit so -- short of the
    // open cards of a seat at the far end (seen on the stand, 2026-12-01:
    // they lay on the river).
    static const float BOARD_MID_X = 0.055;
    static const float BOARD_SPAN = 0.27;
    static const float BOARD_APART = 0.067;
    // A seat's open cards in a row lie on whatever is under them.
    static const float OPEN_LIFT = 0.0009;
    // The trick: each card this far towards the seat that laid it, a little
    // above the mat so that it lies on a dummy's column it reaches; how far
    // from the middle it reaches.
    static const float TRICK_OUT = 0.035;
    static const float TRICK_LIFT = 0.0015;
    static const float TRICK_CLEAR = 0.075;
    // A seat's open cards: a row before it at the mat's edge, its middle this
    // far in from the edge (the rest of the cards a little over it), the cards
    // this far apart; clear of the deck, the board and the bout in the middle.
    static const float OPEN_IN = 0.01;
    static const float OPEN_APART = 0.02;
    // A dummy's suit columns: the columns this far apart, each card this far
    // nearer the middle than the one under it (less when the mat is short that
    // way, down to the least) and this much higher; the columns start as far
    // out as the mat lets their far corners stay on it -- COL_OVER over its
    // edge at most (the owner, 2026-12-01: a card a little over the mat's
    // edge is nothing bad) -- never farther out than COL_FAR.
    static const float CARD_LONG = 0.088;
    static const float CARD_WIDE = 0.063;
    static const float COL_APART = 0.068;
    static const float COL_STEP = 0.018;
    static const float COL_STEP_LEAST = 0.010;
    static const float COL_RISE = 0.00025;
    static const float COL_OVER = 0.025;
    static const float COL_FAR = 0.25;
    // The mat's half sizes.
    static const float HALF_X = 0.25;
    static const float HALF_Z = 0.175;
    // The tricks a seat keeps: a stack this far out and to its right (farther
    // aside when its open cards lie before it), each trick across the one under.
    static const float TAKEN_OUT = 0.13;
    static const float TAKEN_SIDE = 0.07;
    static const float TAKEN_RISE = 0.0004;
    // ... kept this far in from the mat's edges (half a card's length).
    static const float TAKEN_ROOM = 0.044;

    // Whether the line draws a pile where the mat's deck lies: the deck block
    // is hidden while it does.
    static bool HidesDeck(int kind, OZG_WorldLine line)
    {
        if (kind == OZG_WorldKind.DURAK)
            return true;
        if (kind != OZG_WorldKind.TABLE)
            return false;
        // a later game: when one of its zones is the stock, or when every card
        // of the deck is dealt out (bridge, preferans)
        Dirs(line);
        bool stock = false;
        for (int z = 0; z < 8; z++)
        {
            int id = line.Take(3);
            if (id <= OZG_WorldLine.ZONE_END)
                break;
            if (id == OZG_WorldLine.ZONE_STOCK)
                stock = true;
            int n = line.Take(5);
            for (int k = 0; k < n; k++)
            {
                line.Take(10);
                line.Take(4);
            }
            line.Take(6);
            line.Take(4);
        }
        if (stock)
            return true;
        int dealt = line.Take(1);
        return dealt == 1;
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

    // The seat's right, seen from the seat looking at the middle.
    protected static vector RightOf(vector outward)
    {
        return Vector(-outward[2], 0, outward[0]);
    }

    // How far out a dummy's columns can start, `halfWide` either side of
    // their middle line, with both far corners on the mat -- slid along the
    // seat's right (`slide`) when that lets them lie farther out, as a player
    // puts his cards where the mat has room. Never nearer the middle than a
    // card's length past the trick.
    protected static float FitColumns(vector outward, vector right, float halfWide, out float slide)
    {
        float bestFar = 0.0;
        float bestScore = -1.0;
        slide = 0.0;
        for (int i = -10; i <= 10; i++)
        {
            float t = i * 0.01;
            float far = COL_FAR;
            far = Math.Min(far, FarOnMat(outward, right, t + halfWide));
            far = Math.Min(far, FarOnMat(outward, right, t - halfWide));
            float score = far - 0.3 * Math.AbsFloat(t);
            if (score > bestScore)
            {
                bestScore = score;
                bestFar = far;
                slide = t;
            }
        }
        float least = TRICK_CLEAR + CARD_LONG;
        if (bestFar < least)
            bestFar = least;
        return bestFar;
    }

    // The farthest out along `outward` a point `aside` along `right` stays on
    // the mat (COL_OVER over its edge at most).
    protected static float FarOnMat(vector outward, vector right, float aside)
    {
        float far = COL_FAR;
        float cx = right[0] * aside;
        float cz = right[2] * aside;
        far = Math.Min(far, FarOnAxis(outward[0], cx, HALF_X + COL_OVER));
        far = Math.Min(far, FarOnAxis(outward[2], cz, HALF_Z + COL_OVER));
        return far;
    }

    // The largest d with |o * d + c| <= half; 0 when there is none.
    protected static float FarOnAxis(float o, float c, float half)
    {
        if (Math.AbsFloat(o) < 0.001)
        {
            if (Math.AbsFloat(c) <= half)
                return COL_FAR;
            return 0.0;
        }
        if (o > 0)
            return (half - c) / o;
        return (-half - c) / o;
    }

    // How far the mat's edge is from its middle along a direction of it.
    protected static float EdgeAlong(vector d)
    {
        float alongX = FarOnAxis(d[0], 0.0, HALF_X);
        float alongZ = FarOnAxis(d[2], 0.0, HALF_Z);
        return Math.Min(alongX, alongZ);
    }

    // A point moved onto the mat, `room` in from its edges.
    protected static vector OnMat(vector p, float room)
    {
        float x = Math.Clamp(p[0], -HALF_X + room, HALF_X - room);
        float z = Math.Clamp(p[2], -HALF_Z + room, HALF_Z - room);
        return Vector(x, p[1], z);
    }

    // Every seat's open cards (`suits`: SuitsLay of the writer -- 0 a row, 1
    // and on suit columns); `opened` takes the seats that have them.
    protected static void OpenHands(OZG_WorldLine line, array<int> dirs, array<ref OZG_ShowThing> into, int suits = 0, array<int> opened = null)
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
            array<int> codes = new array<int>();
            for (int k = 0; k < n; k++)
                codes.Insert(line.Take(10));
            if (dir == OZG_WorldLine.NO_DIR)
                continue;
            if (opened)
                opened.Insert(seat);
            if (suits > 0)
                Columns(codes, dir, suits, into);
            else
                Row(codes, dir, into);
        }
    }

    // Open cards in a row across the seat's direction, before it at the mat's
    // edge, as it reads them; seven to a row, the next row nearer the middle.
    protected static void Row(array<int> codes, int dir, array<ref OZG_ShowThing> into)
    {
        vector outward = Toward(dir);
        vector across = Vector(outward[2], 0, -outward[0]);
        float yaw = dir * 5.625 + 180.0;
        float rowOut = EdgeAlong(outward) - OPEN_IN;
        int n = codes.Count();
        for (int k = 0; k < n; k++)
        {
            int row = k / 7;
            int inRow = k % 7;
            int inThisRow = n - row * 7;
            if (inThisRow > 7)
                inThisRow = 7;
            float shift = (inRow - (inThisRow - 1) * 0.5) * OPEN_APART;
            vector at = outward * (rowOut - 0.03 * row) + across * shift;
            at = at + Vector(0, OPEN_LIFT + 0.0003 * k, 0);
            int code = codes[k];
            Put(into, Card(code, at, yaw, true));
        }
    }

    // A dummy's cards (bridge's law 41D), an open whist's too: face up before
    // the seat in columns by suit pointing at the middle, the trumps at its
    // right, the other suits red and black by turns; each column high to low
    // from the seat, each card on the one before it and nearer the middle. The
    // seat laid them as it reads them, so the strip of each that shows is its
    // bottom corner -- the right way up from across the table. Whatever way the
    // seat sits from the mat, the columns start at the mat's edge that way.
    protected static void Columns(array<int> codes, int dir, int suits, array<ref OZG_ShowThing> into)
    {
        array<ref array<int>> bySuit = new array<ref array<int>>();
        int s;
        for (s = 0; s < 4; s++)
            bySuit.Insert(new array<int>());
        array<int> odd = new array<int>();
        int k;
        for (k = 0; k < codes.Count(); k++)
        {
            int code = codes[k];
            int face = code % 64;
            if (face == OZG_Cards.NO_FACE || face == OZG_Cards.BACK_FACE)
                continue;
            if (face < 52)
            {
                int suit = face / 13;
                array<int> pile = bySuit[suit];
                pile.Insert(code);
            }
            else
            {
                odd.Insert(code);
            }
        }
        array<int> order = new array<int>();
        ColumnOrder(suits - 2, bySuit, order);
        array<ref array<int>> cols = new array<ref array<int>>();
        int longest = 0;
        for (k = 0; k < order.Count(); k++)
        {
            int suitAt = order[k];
            array<int> col = bySuit[suitAt];
            HighFirst(col);
            cols.Insert(col);
            if (col.Count() > longest)
                longest = col.Count();
        }
        if (odd.Count() > 0)
        {
            cols.Insert(odd);
            if (odd.Count() > longest)
                longest = odd.Count();
        }
        if (cols.Count() == 0)
            return;
        vector outward = Toward(dir);
        vector right = RightOf(outward);
        float half = (cols.Count() - 1) * 0.5;
        float halfWide = half * COL_APART + CARD_WIDE * 0.5;
        float slide;
        float far = FitColumns(outward, right, halfWide, slide);
        float step = COL_STEP;
        if (longest > 1)
        {
            step = (far - TRICK_CLEAR - CARD_LONG) / (longest - 1);
            if (step > COL_STEP)
                step = COL_STEP;
            if (step < COL_STEP_LEAST)
                step = COL_STEP_LEAST;
        }
        float yaw = dir * 5.625 + 180.0;
        for (int c = 0; c < cols.Count(); c++)
        {
            array<int> cards = cols[c];
            float side = (half - c) * COL_APART + slide;
            for (k = 0; k < cards.Count(); k++)
            {
                float reach = far - CARD_LONG * 0.5 - step * k;
                vector at = outward * reach + right * side;
                at = at + Vector(0, COL_RISE * k, 0);
                int cardCode = cards[k];
                Put(into, Card(cardCode, at, yaw, true));
            }
        }
    }

    // The suits' columns from the seat's right: the trumps (`trump`, -1 for
    // none), then the others, red and black by turns where they can be.
    protected static void ColumnOrder(int trump, array<ref array<int>> bySuit, array<int> order)
    {
        array<int> rest = new array<int>();
        for (int s = 0; s < 4; s++)
        {
            array<int> pile = bySuit[s];
            if (s != trump && pile.Count() > 0)
                rest.Insert(s);
        }
        int lastRed = -1;
        if (trump >= 0 && trump < 4)
        {
            array<int> trumps = bySuit[trump];
            if (trumps.Count() > 0)
            {
                order.Insert(trump);
                lastRed = RedSuit(trump);
            }
        }
        while (rest.Count() > 0)
        {
            int pick = 0;
            for (int i = 0; i < rest.Count(); i++)
            {
                int red = RedSuit(rest[i]);
                if (lastRed < 0 || red != lastRed)
                {
                    pick = i;
                    break;
                }
            }
            int suit = rest[pick];
            order.Insert(suit);
            lastRed = RedSuit(suit);
            rest.RemoveOrdered(pick);
        }
    }

    // 1 for hearts and diamonds (OZG_Cards.SUITS "shdc").
    protected static int RedSuit(int suit)
    {
        if (suit == 1 || suit == 2)
            return 1;
        return 0;
    }

    // Cards of one suit, the highest first.
    protected static void HighFirst(array<int> codes)
    {
        for (int i = 1; i < codes.Count(); i++)
        {
            int c = codes[i];
            int rank = (c % 64) % 13;
            int j = i - 1;
            while (j >= 0)
            {
                int other = codes[j];
                int otherRank = (other % 64) % 13;
                if (otherRank >= rank)
                    break;
                codes[j + 1] = other;
                j--;
            }
            codes[j + 1] = c;
        }
    }

    // The tricks each keeper keeps, face down at its front right: a stack, each
    // trick across the one under it, so that they can be counted; beside its
    // open cards when it has them.
    protected static void Taken(OZG_WorldLine line, array<int> dirs, array<int> opened, array<ref OZG_ShowThing> into)
    {
        int look = line.Take(4);
        if (look < 0 || look == 15)
            look = 0;
        for (int guard = 0; guard < OZG_WorldLine.SEATS; guard++)
        {
            int seat = line.Take(4);
            if (seat < 0 || seat == OZG_WorldLine.SEAT_END)
                return;
            int n = line.Take(4);
            int dir = OZG_WorldLine.NO_DIR;
            if (seat < dirs.Count())
                dir = dirs[seat];
            if (dir == OZG_WorldLine.NO_DIR)
                continue;
            vector outward = Toward(dir);
            vector right = RightOf(outward);
            vector at = outward * TAKEN_OUT + right * TAKEN_SIDE;
            if (opened.Find(seat) >= 0)
                at = outward * 0.07 + right * 0.19;
            at = OnMat(at, TAKEN_ROOM);
            for (int k = 0; k < n; k++)
            {
                int across = 1 - k % 2;
                float yaw = dir * 5.625 + 90.0 * across;
                vector up = Vector(0, TAKEN_RISE * k, 0);
                Put(into, Card(OZG_WorldLine.BackCode(look), at + up, yaw, false));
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
        // The trump lies under the stock, crosswise, and sticks out of it
        // towards the middle.
        if (stock > 0)
        {
            Put(into, Card(trump, Vector(DECK_X + 0.02, 0, 0), DECK_YAW + 90.0, true));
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
            float x = -0.02 + 0.065 * col;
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
        // the deck dealt out: OZG_PlaceShow hides the mat's block (HidesDeck)
        line.Take(1);
        int suits = line.Take(3);
        array<int> opened = new array<int>();
        OpenHands(line, dirs, into, suits, opened);
        Taken(line, dirs, opened, into);
    }

    protected static void Zone(int id, array<int> cards, array<int> by, int backs, int backLook, array<int> dirs, array<ref OZG_ShowThing> into)
    {
        int k;
        if (id == OZG_WorldLine.ZONE_BOARD)
        {
            // hold'em's board: face up in a row from the stub on
            int boardN = cards.Count();
            float apart = BOARD_APART;
            if (boardN > 1)
            {
                float fit = (BOARD_SPAN - CARD_WIDE) / (boardN - 1);
                if (fit < apart)
                    apart = fit;
            }
            for (k = 0; k < boardN; k++)
            {
                float bx = BOARD_MID_X + (k - (boardN - 1) * 0.5) * apart;
                int boardCode = cards[k];
                Put(into, Card(boardCode, Vector(bx, 0.0002 * k, 0), 0.0, true));
            }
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
                // laid as the seat reads it, a few degrees off true
                int odd = k % 2;
                float off = 6.0 * odd - 3.0;
                vector spot = Vector(-0.03 + 0.03 * k, 0, 0);
                float yaw = 10.0 * k;
                if (dir != OZG_WorldLine.NO_DIR)
                {
                    spot = Toward(dir) * TRICK_OUT;
                    yaw = dir * 5.625 + 180.0 + off;
                }
                vector lift = Vector(0, TRICK_LIFT + 0.0004 * k, 0);
                int trickCode = cards[k];
                Put(into, Card(trickCode, spot + lift, yaw, true));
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
