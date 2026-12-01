// Where the pieces, the discs and the dice of a line lie on their place (game
// in the world design §5.4, §5.5), in the place's frame: X to the right, Y up,
// Z forward, metres. The open board's picture lies on its model turned half
// round (seen on the stand, 2026-12-01: the frame's "8" and "h..a" at -Z): rank
// 1 and White's home are its +Z, file a its +X. The board turns its +Z to
// White's seat (OZG_BoardPlace.OZG_TurnToward).
class OZG_ShowBoards
{
    // The open board: its field's surface, a square, a1's middle (+X, +Z).
    static const float BOARD_TOP = 0.025;
    static const float SQUARE = 0.035;
    static const float FIRST = 0.1225;
    // A disc: 30 x 7 mm; nardy's are drawn at 0.7 to fit a point of 22 mm.
    static const float DISC_HIGH = 0.007;
    static const float NARDY_SCALE = 0.7;
    // A die: a cube of 16 mm, its origin the middle of its underside.
    static const float DIE_HALF = 0.008;
    // The dice of a dice game lie on the felt (the owner, 2026-12-01: else what
    // is the felt for), a row before each seat this far from its middle --
    // nearer it where a die of the row would stand in the can.
    static const float DICE_OUT = 0.13;
    static const float DICE_APART = 0.02;
    // The felt's surface (300 x 300 mm). The can stands on the ground off a
    // corner of the felt (the owner, 2026-12-01): its model stands it at
    // (-0.19, -0.19), and the model is drawn turned half round its vertical
    // axis, so in the place's frame it stands at (+0.19, +0.19) (seen on the
    // stand, 2026-12-01: the can in the corner no seat looked at). A die's
    // middle keeps this far from the can's: the lid's radius, half a die's
    // diagonal and a little.
    static const float FELT_TOP = 0.006;
    static const float CAN_X = 0.19;
    static const float CAN_Z = 0.19;
    static const float CAN_CLEAR = 0.055;
    // The first of the can's dice laid while a game is on, at (x, z).
    static const float REST_FROM = 0.115;

    static void Lay(int kind, OZG_WorldLine line, array<ref OZG_ShowThing> into)
    {
        if (kind == OZG_WorldKind.CHESS || kind == OZG_WorldKind.DRAUGHTS || kind == OZG_WorldKind.CORNERS)
            Board(kind, line, into);
        else if (kind == OZG_WorldKind.NARDY)
            Nardy(line, into);
        else if (kind == OZG_WorldKind.DICE)
            Dice(line, into);
        else if (kind == OZG_WorldKind.DICE_REST)
            Rest(line, into);
    }

    // ---- looks ---------------------------------------------------------------

    // "Classic" or "Stalker" for a face, by the line's looks.
    protected static string LookOf(int looks, string face)
    {
        array<string> faces = new array<string>();
        OZG_WorldLine.LookFaces(faces);
        int at = faces.Find(face);
        if (at >= 0 && (looks & (1 << at)) != 0)
            return "Stalker";
        return "Classic";
    }

    protected static string DieClassOf(int lookNo)
    {
        if (lookNo == 1)
            return "OZG_Die_Black";
        if (lookNo == 2)
            return "OZG_Die_Red";
        if (lookNo == 3)
            return "OZG_Die_Stalker";
        if (lookNo == 4)
            return "OZG_Die_Stalker_Black";
        if (lookNo == 5)
            return "OZG_Die_Stalker_Red";
        return "OZG_Die";
    }

    // ---- chess, draughts, corners --------------------------------------------

    protected static void Board(int kind, OZG_WorldLine line, array<ref OZG_ShowThing> into)
    {
        int looks = line.Take(15);
        string letters = OZG_WorldLine.CHESS_LETTERS;
        if (kind != OZG_WorldKind.CHESS)
            letters = OZG_WorldLine.DISC_LETTERS;
        for (int sq = 0; sq < 64; sq++)
        {
            int code = line.Take(4);
            if (code <= 0 || code >= letters.Length())
                continue;
            string c = letters.Substring(code, 1);
            int file = sq % 8;
            int rank = sq / 8;
            float x = FIRST - SQUARE * file;
            float z = FIRST - SQUARE * rank;
            if (kind == OZG_WorldKind.CHESS)
                Chessman(c, x, z, looks, into);
            else
                Draughtsman(c, x, z, looks, into);
        }
    }

    // A chess piece: an upper-case letter is White's. The two sides look at
    // each other: White's (at +Z) towards -Z, Black's towards +Z. A classic
    // piece looks along its model's +Z (the knight's muzzle), a stalker
    // figurine along its -Z (the owner, 2026-12-01: "they stand back to back").
    protected static void Chessman(string c, float x, float z, int looks, array<ref OZG_ShowThing> into)
    {
        string up = c;
        up.ToUpper();
        string side = "b";
        float yaw = 0.0;
        if (up == c)
        {
            side = "w";
            yaw = 180.0;
        }
        string face = side + up;
        string look = LookOf(looks, face);
        if (look == "Stalker")
            yaw = yaw + 180.0;
        string item = OZG_BoardRead.ClassOf(face, look);
        into.Insert(OZG_ShowThing.Of(item, Vector(x, BOARD_TOP, z), yaw));
    }

    // A disc of draughts or corners; a king (W, B) turned over: the classic
    // disc shows the crown on its underside (the owner, 2026-12-01), the
    // stalker one its other portrait.
    protected static void Draughtsman(string c, float x, float z, int looks, array<ref OZG_ShowThing> into)
    {
        string side = "b";
        float yaw = 0.0;
        if (c == "w" || c == "W")
        {
            side = "w";
            yaw = 180.0;
        }
        string face = side + "D";
        string look = LookOf(looks, face);
        string item = OZG_BoardRead.ClassOf(face, look);
        bool king = c == "W" || c == "B";
        if (!king)
        {
            into.Insert(OZG_ShowThing.Of(item, Vector(x, BOARD_TOP, z), yaw));
            return;
        }
        OZG_ShowThing over = OZG_ShowThing.Of(item, Vector(x, BOARD_TOP + DISC_HIGH, z), 0);
        over.AY = Vector(0, -1, 0);
        over.AZ = Vector(0, 0, -1);
        over.Turn(yaw);
        into.Insert(over);
    }

    // ---- nardy ---------------------------------------------------------------

    // The middle of a column of points: six on each side of the bar.
    protected static float ColumnX(int c)
    {
        if (c <= 5)
            return -0.129 + 0.022 * c;
        return 0.019 + 0.022 * (c - 6);
    }

    protected static void Nardy(OZG_WorldLine line, array<ref OZG_ShowThing> into)
    {
        int looks = line.Take(15);
        string white = OZG_BoardRead.ClassOf("wD", LookOf(looks, "wD"));
        string black = OZG_BoardRead.ClassOf("bD", LookOf(looks, "bD"));
        for (int p = 0; p < 24; p++)
        {
            int count = line.Take(5) - 15;
            if (count == 0)
                continue;
            string item = white;
            if (count < 0)
            {
                item = black;
                count = -count;
            }
            // As the window draws them from White's side (BNWhere): points
            // 1..12 of White's count along White's edge (+Z), 1 at the -X end;
            // 13..24 along the far edge, 13 at the +X end.
            float x = ColumnX(p);
            float sign = 1.0;
            if (p >= 12)
            {
                x = ColumnX(23 - p);
                sign = -1.0;
            }
            for (int n = 0; n < count; n++)
            {
                int along = n % 5;
                int layer = n / 5;
                float z = sign * (0.1295 - 0.021 * along);
                float y = BOARD_TOP + DISC_HIGH * NARDY_SCALE * layer;
                OZG_ShowThing t = OZG_ShowThing.Of(item, Vector(x, y, z), 0);
                t.Scale = NARDY_SCALE;
                into.Insert(t);
            }
        }
        int barWhite = line.Take(4);
        int barBlack = line.Take(4);
        int offWhite = line.Take(4);
        int offBlack = line.Take(4);
        Bar(white, barWhite, 1.0, into);
        Bar(black, barBlack, -1.0, into);
        Off(white, offWhite, 1.0, into);
        Off(black, offBlack, -1.0, into);
        int thrown = line.Take(1);
        int d0 = line.Take(6);
        int d1 = line.Take(6);
        if (thrown != 1)
            return;
        // In the middle of the right half as White sees it (-X).
        DieAt(d0, Vector(-0.065, BOARD_TOP, 0), 15.0, into);
        DieAt(d1, Vector(-0.087, BOARD_TOP, 0), -20.0, into);
    }

    protected static void Bar(string item, int count, float sign, array<ref OZG_ShowThing> into)
    {
        for (int n = 0; n < count; n++)
        {
            OZG_ShowThing t = OZG_ShowThing.Of(item, Vector(0, BOARD_TOP, sign * (0.035 + 0.022 * n)), 0);
            t.Scale = NARDY_SCALE;
            into.Insert(t);
        }
    }

    // Borne off: a row on the ground just outside the owner's edge (White's +Z).
    protected static void Off(string item, int count, float sign, array<ref OZG_ShowThing> into)
    {
        for (int n = 0; n < count; n++)
        {
            OZG_ShowThing t = OZG_ShowThing.Of(item, Vector(-0.147 + 0.021 * n, 0, sign * 0.175), 0);
            t.Scale = NARDY_SCALE;
            into.Insert(t);
        }
    }

    // ---- dice ----------------------------------------------------------------

    // A die (OZG_WorldLine.DieCode) lying on a surface at `at`, its face up and
    // turned `yawDeg`. At rest the model shows 1 up and 6 down; the turns that
    // bring 2, 5, 3 and 4 up are the ones seen to do it on the stand (2026-12-01:
    // the turns read off die.py's words showed each face's opposite). It turns
    // about its middle.
    static void DieAt(int code, vector at, float yawDeg, array<ref OZG_ShowThing> into)
    {
        if (code < 0)
            return;
        int face = code / 8;
        int lookNo = code % 8;
        if (face < 1 || face > 6)
            return;
        OZG_ShowThing t = new OZG_ShowThing();
        t.Item = DieClassOf(lookNo);
        if (face == 6)
        {
            t.AY = Vector(0, -1, 0);
            t.AZ = Vector(0, 0, -1);
        }
        else if (face == 2)
        {
            t.AY = Vector(0, 0, 1);
            t.AZ = Vector(0, -1, 0);
        }
        else if (face == 5)
        {
            t.AY = Vector(0, 0, -1);
            t.AZ = Vector(0, 1, 0);
        }
        else if (face == 3)
        {
            t.AX = Vector(0, -1, 0);
            t.AY = Vector(1, 0, 0);
        }
        else if (face == 4)
        {
            t.AX = Vector(0, 1, 0);
            t.AY = Vector(-1, 0, 0);
        }
        t.Turn(yawDeg);
        // The middle stays a half above the surface; the origin is the middle
        // of the model's underside, wherever that now looks.
        vector middle = at + Vector(0, DIE_HALF, 0);
        t.Pos = middle - t.AY * DIE_HALF;
        into.Insert(t);
    }

    // Each seat's last throw before it, on the felt.
    protected static void Dice(OZG_WorldLine line, array<ref OZG_ShowThing> into)
    {
        int seats = line.Take(3);
        for (int s = 0; s < seats; s++)
        {
            int dir = line.Take(6);
            int n = line.Take(3);
            if (dir < 0 || n < 0)
                return;
            float angle = dir * 5.625;
            float r = angle * Math.DEG2RAD;
            vector outward = Vector(Math.Sin(r), 0, Math.Cos(r));
            vector across = Vector(Math.Cos(r), 0, -Math.Sin(r));
            float reach = DICE_OUT;
            for (int tries = 0; tries < 8; tries++)
            {
                if (!RowInCan(outward, across, reach, n))
                    break;
                reach = reach - 0.01;
            }
            vector middle = outward * reach + Vector(0, FELT_TOP, 0);
            for (int k = 0; k < n; k++)
            {
                int code = line.Take(6);
                float shift = (k - (n - 1) * 0.5) * DICE_APART;
                vector at = middle + across * shift;
                int jitter = (s * 37 + k * 53) % 30 - 15;
                DieAt(code, at, angle + jitter, into);
            }
        }
    }

    // Whether a row of `n` dice `reach` out would have a die in the can.
    protected static bool RowInCan(vector outward, vector across, float reach, int n)
    {
        for (int k = 0; k < n; k++)
        {
            float shift = (k - (n - 1) * 0.5) * DICE_APART;
            vector at = outward * reach + across * shift;
            float dx = at[0] - CAN_X;
            float dz = at[2] - CAN_Z;
            if (dx * dx + dz * dz < CAN_CLEAR * CAN_CLEAR)
                return true;
        }
        return false;
    }

    // "A game is on": the can's dice in a row on the felt, by the corner the
    // can stands off.
    protected static void Rest(OZG_WorldLine line, array<ref OZG_ShowThing> into)
    {
        int n = line.Take(3);
        for (int k = 0; k < n; k++)
        {
            int code = line.Take(6);
            int jitter = (k * 53) % 30 - 15;
            float x = REST_FROM - DICE_APART * k;
            DieAt(code, Vector(x, FELT_TOP, REST_FROM), jitter, into);
        }
    }
}
