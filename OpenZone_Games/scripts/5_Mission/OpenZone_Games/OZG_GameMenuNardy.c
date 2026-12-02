// Nardy in the board's window (boards and dice design §5.5 to §5.7, §7): the design
// canvas's boards "Довгі нарди" and "Короткі нарди", built of ozg_bwin_nardy.layout by
// tools/make_board_win.py. The board's other side: 24 points, the bar between the halves,
// the dice of the throw on the right half; left the game, the other player and the
// throw (its button, swapping a die before it); right the log, the discs borne off of
// each side, sleight of hand, the draw and the resignation, the player himself.
//
// The throw (the canvas of 2026-11-27): a can of dice stands in the throw's panel beside
// its words; it is shaken and tipped there, and the two dice fly out of it onto the board,
// seen by both players. Swapping a die is the dice windows' own window, opened over the
// board by the panel's button; a swap seen is a die seen flying into the can. The can, the
// dice and that window are OZG_GameMenuCans.c's.
//
// The game counts the points 1 to 24 the way White does, White moving down to 1; the
// canvas lays a point q = 24 - point out from the top right corner leftwards and back
// along the bottom (Black sees the board turned half round). A move is picked a disc, then
// a point; bearing off is the player's own tray, right. The step played flies
// (OZG_Flights.c): the disc from where it stood, a disc it hit to the bar, a disc
// borne off into its tray.
modded class OZG_GameMenu
{
    // The board's measures in the window (the canvas): its corner, the frame, a half, the
    // bar, a point's width, a checker.
    protected static const float BN_X = 360.0;
    protected static const float BN_Y = 10.0;
    protected static const float BN_EDGE = 55.0;
    protected static const float BN_HALF = 363.0;
    protected static const float BN_BAR = 44.0;
    protected static const float BN_PW = 60.5;
    protected static const float BN_CK = 54.0;

    // The position as read: the discs on each point (White up, Black down; point 1 at
    // [0]), on the bar and borne off, White first.
    protected ref array<int> m_BNPts;
    protected int m_BNBarW;
    protected int m_BNBarB;
    protected int m_BNOffW;
    protected int m_BNOffB;
    // The point picked to move from (1 .. 24, 25 the bar), -1 for none.
    protected int m_BNSel = -1;
    // The log's lines the throw being played has not shown yet (they tell what fell).
    protected int m_BNLogSeen = -1;
    // "Put back" at nardy picks the tray first: "w" or "b".
    protected string m_BNSlWho = "";
    // The key a disc flies under (OZG_GameMenuBoard.c, BWLay): BN_KEY and the point for a
    // point's top disc, BN_KEY + 25 and + 26 for the top disc White and Black have on the
    // bar, BN_KEY itself for a disc borne off -- of the colour m_BNOffWhite says.
    protected static const int BN_KEY = 100;
    protected bool m_BNOffWhite;

    protected bool BWNardy()
    {
        return m_V && (m_V.GameId == OZG_NardyConst.LONG_ID || m_V.GameId == OZG_NardyConst.SHORT_ID);
    }

    // ------------------------------------------------------------ reading

    protected void BNRead()
    {
        if (!m_BNPts)
            m_BNPts = new array<int>();
        m_BNPts.Clear();
        m_BNBarW = 0;
        m_BNBarB = 0;
        m_BNOffW = 0;
        m_BNOffB = 0;
        for (int z = 0; z < 24; z++)
            m_BNPts.Insert(0);
        if (!m_BPub || m_BPub.Points == "")
            return;
        array<string> parts = new array<string>();
        m_BPub.Points.Split("|", parts);
        if (parts.Count() < 3)
            return;
        array<string> pts = new array<string>();
        parts[0].Split(",", pts);
        for (int i = 0; i < 24 && i < pts.Count(); i++)
            m_BNPts[i] = pts[i].ToInt();
        array<string> bar = new array<string>();
        parts[1].Split(",", bar);
        if (bar.Count() == 2)
        {
            m_BNBarW = bar[0].ToInt();
            m_BNBarB = bar[1].ToInt();
        }
        array<string> off = new array<string>();
        parts[2].Split(",", off);
        if (off.Count() == 2)
        {
            m_BNOffW = off[0].ToInt();
            m_BNOffB = off[1].ToInt();
        }
    }

    // The position in the game's own class, for the pips left to go.
    protected OZG_NardyBoard BNBoard()
    {
        OZG_NardyBoard b = new OZG_NardyBoard();
        b.SetUp(m_V.GameId == OZG_NardyConst.LONG_ID);
        for (int i = 0; i < 24; i++)
            b.Pts[i] = m_BNPts[i];
        b.Bar[0] = m_BNBarW;
        b.Bar[1] = m_BNBarB;
        b.Off[0] = m_BNOffW;
        b.Off[1] = m_BNOffB;
        return b;
    }

    protected int BNPips(int side)
    {
        OZG_NardyBoard b = BNBoard();
        int pips = 0;
        for (int g = 1; g <= 24; g++)
            pips = pips + b.PosOf(side, g) * b.Mine(side, g);
        if (side == 0)
            pips = pips + m_BNBarW * OZG_NardyConst.BAR_POS;
        else
            pips = pips + m_BNBarB * OZG_NardyConst.BAR_POS;
        return pips;
    }

    // This seat's steps: "m:<from>:<to>:<die>".
    protected void BNSteps(array<string> into)
    {
        into.Clear();
        if (!m_BOwn || !m_BOwn.Buttons)
            return;
        for (int i = 0; i < m_BOwn.Buttons.Count(); i++)
        {
            OZG_GButton b = m_BOwn.Buttons[i];
            if (b && b.Move.IndexOf("m:") == 0)
                into.Insert(b.Move);
        }
    }

    // A step's two ends: a point (1 .. 24), 25 the bar, 0 off.
    protected void BNEnds(string step, out int from, out int to)
    {
        from = -1;
        to = -1;
        array<string> p = new array<string>();
        step.Split(":", p);
        if (p.Count() != 4)
            return;
        if (p[1] == OZG_NardyConst.BAR)
            from = OZG_NardyConst.BAR_POS;
        else
            from = p[1].ToInt();
        if (p[2] == OZG_NardyConst.OFF)
            to = 0;
        else
            to = p[2].ToInt();
    }

    // ------------------------------------------------------------ where things are

    // The canvas's place of a point: its column (0 .. 11, left to right) and its row.
    protected void BNWhere(int point, out int col, out bool top)
    {
        int q = 24 - point;
        if (m_BFlip)
            q = (q + 12) % 24;
        if (q < 12)
        {
            col = 11 - q;
            top = true;
            return;
        }
        col = q - 12;
        top = false;
    }

    protected float BNColX(int col)
    {
        if (col < 6)
            return BN_X + BN_EDGE + col * BN_PW;
        return BN_X + BN_EDGE + BN_HALF + BN_BAR + (col - 6) * BN_PW;
    }

    // The point under a place of the window (units): 1 .. 24, 25 the bar, -1 none.
    protected int BNPointAt(float x, float y)
    {
        bool top;
        if (y >= BN_Y + BN_EDGE && y <= BN_Y + BN_EDGE + 360)
            top = true;
        else if (y >= BN_Y + 880 - BN_EDGE - 360 && y <= BN_Y + 880 - BN_EDGE)
            top = false;
        else
            return -1;
        float barX = BN_X + BN_EDGE + BN_HALF;
        if (x >= barX && x < barX + BN_BAR)
            return OZG_NardyConst.BAR_POS;
        int col = -1;
        if (x >= BN_X + BN_EDGE && x < barX)
            col = (x - BN_X - BN_EDGE) / BN_PW;
        else if (x >= barX + BN_BAR && x < barX + BN_BAR + 6 * BN_PW)
            col = 6 + (x - barX - BN_BAR) / BN_PW;
        if (col < 0 || col > 11)
            return -1;
        int q = 12 + col;
        if (top)
            q = 11 - col;
        if (m_BFlip)
            q = (q + 12) % 24;
        return 24 - q;
    }

    // ------------------------------------------------------------ painting

    override protected void BWNardyPaint()
    {
        // The position drawn last, for the step played since to fly.
        bool newer = false;
        bool moved = false;
        if (m_BPub && m_BPub.Points != m_BNShown)
        {
            moved = true;
            if (m_BNShown != "" && m_V.Rev > m_BNShownRev && m_BNPts)
                newer = true;
        }
        OZG_NardyBoard was = null;
        if (newer)
            was = BNBoard();
        BNRead();
        if (!BWPlaying())
            m_BNSel = -1;
        BWPoolsBegin();
        DTBegin();
        m_DTBlocked = false;
        BNThrowSeen();
        m_BNBadgesUsed = 0;
        if (was)
            BNPlanFlight(was);
        else if (moved)
            BWAnimClear();
        BNPaintTitle();
        BNPaintPlate("OZG_BOpp", BWTopSeat(), false);
        BNPaintPlate("OZG_BMe", BWBottomSeat(), true);
        BWPaintLog();
        BNPaintThrow();
        BNPaintOff();
        BNPaintActions();
        BNPaintField();
        DTSwapKeep();
        DTEnd();
        BWPoolsEnd();
        DTPaintSwapDlg();
        DTPaintPickDlg();
        if (m_BNBadges)
        {
            for (int b = m_BNBadgesUsed; b < m_BNBadges.Count(); b++)
            {
                if (m_BNBadges[b])
                    m_BNBadges[b].Show(false);
            }
        }
        BWPaintDialogs();
        if (m_BPub)
        {
            m_BNShown = m_BPub.Points;
            m_BNShownRev = m_V.Rev;
        }
        BWTickPieces(0);
    }

    protected void BNPaintTitle()
    {
        OZG_Game sample = OZG_Games.Sample(m_V.GameId);
        string game = "";
        if (sample)
            game = Tr(sample.LabelKey());
        BWSetText("OZG_BTitle", game);
        string sub = Tr("STR_OZG_BWIN_NARDY_SUB_LONG");
        if (m_V.GameId == OZG_NardyConst.SHORT_ID)
            sub = Tr("STR_OZG_BWIN_NARDY_SUB_SHORT");
        array<string> lines = new array<string>();
        BWWrap(BWText("OZG_BSub0"), sub, 302, 2, lines);
        string s0 = "";
        string s1 = "";
        if (lines.Count() > 0)
            s0 = lines[0];
        if (lines.Count() > 1)
            s1 = lines[1];
        BWSetText("OZG_BSub0", s0);
        BWSetText("OZG_BSub1", s1);
        TextWidget label = BWText("OZG_BBtnGameText");
        if (label)
        {
            label.SetText(Tr1("STR_OZG_BWIN_GAME", game));
            float tw = BWTextW(label);
            Widget chev = BW("OZG_BBtnGameChev");
            if (chev)
            {
                chev.Show(BWMenuAllowed());
                BWMove(chev, 30 + 65.5 + tw / 2 + 6, 122);
            }
        }
        // whose dice: the game's first option; the host changes it between games
        // the canvas: "Кості: господаря", the dice's word small
        BWSetText("OZG_BBtnDiceText", Tr1("STR_OZG_BWIN_DICE_CHIP", OZG_Text.LowerFirst(VariantLabel())));
    }

    protected void BNPaintPlate(string p, int seat, bool bottom)
    {
        bool mine = bottom && seat >= 0 && seat == m_V.Mine;
        bool taken = BWTaken(seat);
        string name = Tr("STR_OZG_BWIN_FREE_SEAT");
        if (taken)
            name = SeatName(seat);
        TextWidget nameW = BWText(p + "Name");
        if (nameW)
            nameW.SetText(name);
        BWShow(p + "You", mine);
        if (mine && nameW)
            BWMove(BW(p + "You"), 68 + BWTextW(nameW) + 4, 14.5);
        bool white = bottom;
        if (m_BPub && m_BPub.White >= 0)
            white = seat == m_BPub.White;
        int side = 1;
        if (white)
            side = 0;
        string colour = Tr("STR_OZG_BWIN_SIDE_BLACK");
        if (white)
            colour = Tr("STR_OZG_BWIN_SIDE_WHITE");
        string line = colour;
        if (m_BPub && m_BPub.White >= 0)
            line = Tr2("STR_OZG_BWIN_TO_GO", colour, BNPips(side).ToString());
        BWSetText(p + "Side", line);
        ImageWidget av = ImageWidget.Cast(BW(p + "AvPic"));
        if (av)
        {
            av.LoadImageFile(0, BNTop(white, false));
            av.SetImage(0);
            av.Show(taken);
        }
        // the chip and the ring, as at chess
        bool turn = BWPlaying() && m_BPub.Turn == seat;
        string chip = Tr("STR_OZG_BWIN_WATCHING");
        int chipBg = ARGB(255, 40, 43, 28);
        int chipFg = ARGB(255, 166, 217, 160);
        int ring = ARGB(255, 46, 34, 23);
        if (!taken)
        {
            chip = Tr("STR_OZG_BWIN_WAITING");
            chipBg = ARGB(255, 45, 36, 27);
            chipFg = ARGB(255, 184, 165, 133);
        }
        else if (mine)
        {
            chip = Tr("STR_OZG_BWIN_THEIR_MOVE");
            chipBg = ARGB(255, 45, 36, 27);
            chipFg = ARGB(255, 184, 165, 133);
            if (BWOver())
                chip = Tr("STR_OZG_BWIN_OVER");
            else if (!BWPlaying())
                chip = Tr("STR_OZG_BWIN_WAITING");
            else if (turn)
            {
                chip = Tr("STR_OZG_BWIN_YOUR_MOVE");
                chipBg = ARGB(255, 61, 48, 29);
                chipFg = ARGB(255, 231, 194, 122);
                ring = ARGB(255, 201, 164, 92);
            }
        }
        else if (!BWLooks(seat))
        {
            chip = Tr("STR_OZG_BWIN_AWAY");
            chipBg = ARGB(255, 57, 42, 21);
            chipFg = ARGB(255, 240, 196, 106);
        }
        else if (turn)
        {
            chip = Tr("STR_OZG_BWIN_THINKING");
            ring = ARGB(255, 138, 106, 62);
        }
        BWPaintNamed(p + "PlateEdge", ring);
        TextWidget chipText = BWText(p + "ChipText");
        Widget chipBox = BW(p + "Chip");
        if (chipText && chipBox)
        {
            chipText.SetText(chip);
            chipText.SetColor(chipFg);
            float tw = BWTextW(chipText);
            float cw = 10 + tw + 10;
            chipText.SetSize((tw + 2) * m_K, 15 * m_K);
            chipBox.SetPos((318 - cw) * m_K, 21 * m_K);
            chipBox.SetSize(cw * m_K, 24 * m_K);
            Widget pill = BW(p + "ChipBg");
            BWFit(pill, cw, 24, 12);
            BWPaint(pill, chipBg);
        }
    }

    // A checker seen from above: the disc's top in the look of the set's discs.
    protected string BNTop(bool white, bool shadow)
    {
        if (shadow)
            return "set:ozg_discs_top image:top_s";
        string face = "bD";
        if (white)
            face = "wD";
        string look = BWLookOf(face);
        string side = "b";
        if (white)
            side = "w";
        if (look == "stalker")
            return "set:ozg_discs_top image:top_stalker_" + side;
        return "set:ozg_discs_top image:top_classic_" + side;
    }

    // The throw: whose dice, what to do now, the throw's button, the can and dice's, the
    // swap's.
    protected void BNPaintThrow()
    {
        // whose dice are thrown: the board's (the host's), each his own, by wish
        string whose = VariantValue();
        if (whose != "")
            whose = Tr("STR_OZG_BWIN_THROW_WHOSE_" + BWUpper(whose));
        BWSetText("OZG_BThrowWhose", whose);
        string text = "";
        bool myTurn = BWPlaying() && m_BPub.Turn == m_V.Mine;
        bool canThrow = myTurn && BWButton(OZG_NardyConst.M_THROW);
        array<string> steps = new array<string>();
        BNSteps(steps);
        if (BWOver())
        {
            text = Tr("STR_OZG_BWIN_N_OVER");
        }
        else if (BWPlaying() && myTurn && canThrow)
        {
            text = Tr("STR_OZG_BWIN_N_YOUR_THROW");
        }
        else if (BWPlaying() && myTurn)
        {
            // the dice left to play, as the canvas lists them: "3, 1"
            string diceLeft = m_BPub.DiceLeft;
            diceLeft.Replace(" ", ", ");
            text = Tr1("STR_OZG_BWIN_N_MOVE", diceLeft);
        }
        else if (BWPlaying())
        {
            int other = m_BPub.Turn;
            if (!BWLooks(other))
                text = Tr1("STR_OZG_BWIN_N_AWAY", SeatName(other));
            else
                text = Tr1("STR_OZG_BWIN_N_THEIRS", SeatName(other));
        }
        // while his own throw is still in the can, nothing is said of what fell
        bool hidden = m_DTFx == "gather" || m_DTFx == "shake" || m_DTFx == "tip";
        if (hidden && BWPlaying())
        {
            text = Tr1("STR_OZG_BWIN_N_THROWS", SeatName(m_DTThrower));
            if (m_DTThrower == m_V.Mine)
                text = Tr("STR_OZG_BWIN_N_THROWING");
        }
        array<string> lines = new array<string>();
        BWWrap(BWText("OZG_BThrowText0"), text, 208, 3, lines);
        // the words beside the can, in the middle of its height
        float textY = 44 + (101 - lines.Count() * 19) / 2;
        for (int t = 0; t < 3; t++)
        {
            string line = "";
            if (t < lines.Count())
                line = lines[t];
            string tn = "OZG_BThrowText" + t.ToString();
            BWSetText(tn, line);
            BWMove(BW(tn), 110, textY + t * 19);
        }
        bool busy = DTBusy();
        if (busy)
            canThrow = false;
        // the throw's button: gold when it may be pressed
        int bg = ARGB(255, 58, 44, 28);
        int fg = ARGB(255, 160, 143, 115);
        if (canThrow)
        {
            bg = ARGB(255, 201, 164, 92);
            fg = ARGB(255, 26, 18, 10);
        }
        BWPaintNamed("OZG_BBtnThrowBoxBg", bg);
        BWInk("OZG_BBtnThrowText", fg);
        // the can: the seat's that throws next, or that threw; shaken and tipped with a
        // throw, empty while its dice lie on the board, ringed while a throw is due
        int canSeat = -1;
        if (m_BPub)
            canSeat = m_BPub.Turn;
        if (m_DTFx != "" && m_DTThrower >= 0)
            canSeat = m_DTThrower;
        if (canSeat < 0 && m_BPub)
            canSeat = m_BPub.White;
        m_BNCanSeat = canSeat;
        // between games the board's can stands in the panel all the same
        OZG_DTCan can = DTCanOf(DTCanId(canSeat));
        if (can)
        {
            array<string> looks = new array<string>();
            looks.Insert(DTLookAt(canSeat, 0, false));
            looks.Insert(DTLookAt(canSeat, 1, false));
            string state = DTCanFx(canSeat);
            if (state == "")
            {
                state = "full";
                if (BNDiceOut())
                    state = "empty";
            }
            bool glow = canThrow || (m_DTFx != "" && m_DTFx != "linger");
            DTCanSet(can, 28, 286, 1.1, state, 100, DTArmy(canSeat), looks, glow);
        }
        // "Банка й кості" (a can or dice to choose, between games too) and under it
        // "Підмінити кістку" (while the server lets this player swap at all): 38 high
        // each, 10 apart, the panel's 12 under the last
        float h = 210;
        bool picks = DTPickButton(12, h - 2, 306, true);
        if (picks)
            h = h + 48;
        bool swaps = DTSwapButton(12, h - 2, 306, BWPlaying());
        if (swaps)
            h = h + 48;
        Widget throwW = BW("OZG_BThrow");
        if (throwW)
            throwW.SetSize(330 * m_K, h * m_K);
        Widget boxW = BW("OZG_BThrowBox");
        if (boxW)
            boxW.SetSize(330 * m_K, h * m_K);
        Widget edge = BW("OZG_BThrowBoxEdge");
        BWFit(edge, 330, h, 8);
        BWPaint(edge, ARGB(255, 201, 164, 92));
        BWFit(BW("OZG_BThrowBoxBg"), 328, h - 2, 7);
    }

    // The seat whose can stands in the throw's panel.
    protected int m_BNCanSeat = -1;

    // Do the dice of the throw lie on the board: the seat to move has thrown, or a throw
    // is seen flying and lying (one with no step to make lies a moment, then goes).
    protected bool BNDiceOut()
    {
        if (!m_BPub)
            return false;
        if (m_DTFx == "gather" || m_DTFx == "shake" || m_DTFx == "tip")
            return false;
        if (m_DTFx == "fly" || m_DTFx == "linger")
            return true;
        return m_BPub.Thrown == 1;
    }

    // A throw told by the view (the game's number of throws grew): the can is shaken and
    // tipped, then the dice fly out. Nardy's view moves no disc with a throw, so it is
    // shown at once -- but for what tells of the dice, which waits for them to fall.
    protected void BNThrowSeen()
    {
        if (!m_BPub || !m_V)
        {
            m_DTThrowsSeen = -1;
            return;
        }
        string deal = m_V.PlaceId + "/" + m_V.GameId + "/" + m_V.DealNo.ToString();
        bool same = deal == m_DTDealSeen && m_DTThrowsSeen >= 0;
        int had = m_DTThrowsSeen;
        m_DTDealSeen = deal;
        m_DTThrowsSeen = m_BPub.Throws;
        if (m_DTFx == "")
            m_BNLogSeen = m_V.Log.Count();
        if (!same || m_BPub.Throws <= had || m_BPub.ThrowSeat < 0)
            return;
        // the dice of the throw: the two of the seat that threw
        m_DTThrower = m_BPub.ThrowSeat;
        m_DTThrowAt.Clear();
        m_DTThrowFaces.Clear();
        array<int> thrown = new array<int>();
        OZG_DiceText.Parse(m_BPub.Dice, thrown);
        for (int i = 0; i < 2 && i < thrown.Count(); i++)
        {
            int place = i;
            if (m_BPub.DiceAt && i < m_BPub.DiceAt.Count())
                place = m_BPub.DiceAt[i];
            int face = thrown[i];
            m_DTThrowAt.Insert(place);
            m_DTThrowFaces.Insert(face);
        }
        m_DTSwapOpen = false;
        m_DTPickOpen = false;
        m_DTFx = "shake";
        m_DTFxLeft = 0.62;
        DTThrowSound(OZG_SoundIds.RATTLE);
    }

    override protected bool DTThrowLies()
    {
        if (m_Style != "board_nardy")
            return super.DTThrowLies();
        return m_BPub && m_BPub.Thrown == 1;
    }

    // Nardy's can stands in the throw's panel: the dice go home into its mouth.
    override protected bool DTHomeOf(int seat, out float x, out float y)
    {
        if (m_Style != "board_nardy")
            return super.DTHomeOf(seat, x, y);
        x = 127;
        y = 323;
        return true;
    }

    override protected bool DTMyThrowNext()
    {
        if (m_Style != "board_nardy")
            return super.DTMyThrowNext();
        return BWPlaying() && m_BPub.Turn == m_V.Mine && BWButton(OZG_NardyConst.M_THROW);
    }

    // The log while a throw is still in the can: without the lines that tell what fell.
    override protected void BWPaintLog()
    {
        bool hidden = m_DTFx == "gather" || m_DTFx == "shake" || m_DTFx == "tip";
        if (m_Style != "board_nardy" || !hidden || !m_V || m_BNLogSeen < 0)
        {
            super.BWPaintLog();
            return;
        }
        int fresh = m_V.Log.Count() - m_BNLogSeen;
        if (fresh <= 0)
            fresh = 1;
        array<string> kept = new array<string>();
        int n = m_V.Log.Count();
        for (int i = 0; i < fresh && n > 0; i++)
        {
            n--;
            kept.InsertAt(m_V.Log[n], 0);
            m_V.Log.RemoveOrdered(n);
        }
        super.BWPaintLog();
        for (int k = 0; k < kept.Count(); k++)
            m_V.Log.Insert(kept[k]);
    }

    // A die swapped at nardy (the server's word): a die flies from the hand of the one who
    // did it -- this player's own under the panel, the other's from his plate -- into the
    // can, and the one taken out flies back.
    override protected void DTSawPlay(OZG_WDiceSaw saw)
    {
        if (m_Style != "board_nardy")
        {
            super.DTSawPlay(saw);
            return;
        }
        float ax = 300;
        float ay = 190;
        if (saw.SeatNo == m_V.Mine)
        {
            ax = 58;
            ay = 470;
        }
        OZG_DTCan can = null;
        if (m_DTCans)
        {
            string id = DTCanId(saw.SeatNo);
            for (int i = 0; i < m_DTCans.Count(); i++)
            {
                if (m_DTCans[i].m_Id == id && m_DTCans[i].m_Used)
                    can = m_DTCans[i];
            }
        }
        bool noticed = saw.Noticed == 1;
        DTSwapPlay(saw.SeatNo, saw.InLook, saw.OutLook, noticed, ax, ay, 49, 276, can);
        if (noticed)
        {
            string who = Tr1("STR_OZG_SAY_DSWAP_SEEN", SeatName(saw.SeatNo));
            DTToast(who, "", Tr("STR_OZG_DWIN_SWAP_SEEN_SUB"), true);
            return;
        }
        int placeNo = saw.Place + 1;
        string what = DTDieNameAcc(saw.InLook);
        string did = Tr2("STR_OZG_DWIN_SWAP_DID", what, placeNo.ToString());
        DTToast(did, "", Tr("STR_OZG_DWIN_SWAP_DID_SUB"), false);
    }

    // The two trays: the other side's left, this player's right (the button to bear off).
    protected void BNPaintOff()
    {
        bool meWhite = !m_BFlip;
        int mineOff = m_BNOffW;
        int theirsOff = m_BNOffB;
        string mineTitle = Tr("STR_OZG_BWIN_OFF_W");
        string theirsTitle = Tr("STR_OZG_BWIN_OFF_B");
        if (!meWhite)
        {
            mineOff = m_BNOffB;
            theirsOff = m_BNOffW;
            mineTitle = Tr("STR_OZG_BWIN_OFF_B");
            theirsTitle = Tr("STR_OZG_BWIN_OFF_W");
        }
        BWSetText("OZG_BOffBTitle", OZG_Text.Upper(theirsTitle));
        BWSetText("OZG_BOffWTitle", OZG_Text.Upper(mineTitle));
        BWSetText("OZG_BOffBCount", Tr1("STR_OZG_BWIN_OFF_COUNT", theirsOff.ToString()));
        BWSetText("OZG_BOffWCount", Tr1("STR_OZG_BWIN_OFF_COUNT", mineOff.ToString()));
        BNOffStack("OZG_BOffBStack", theirsOff, !meWhite);
        BNOffStack("OZG_BOffWStack", mineOff, meWhite);
        // my tray lit when a disc may be borne off there, or a disc put back from it
        bool lit = m_BWSl == OZG_DuelConst.S_BACK;
        array<string> steps = new array<string>();
        BNSteps(steps);
        for (int i = 0; i < steps.Count() && !lit; i++)
        {
            int from;
            int to;
            BNEnds(steps[i], from, to);
            if (from == m_BNSel && to == 0)
                lit = true;
        }
        int ring = ARGB(255, 46, 34, 23);
        if (lit)
            ring = ARGB(255, 231, 194, 122);
        BWPaintNamed("OZG_BOffWBoxEdge", ring);
    }

    // The discs borne off, a bar each, from the bottom up (the canvas: 64 x 6, 2 apart).
    protected void BNOffStack(string name, int n, bool white)
    {
        Widget stack = BW(name);
        if (!stack)
            return;
        Widget child = stack.GetChildren();
        while (child)
        {
            Widget next = child.GetSibling();
            child.Unlink();
            child = next;
        }
        float pitch = 8;
        if (n > 6)
            pitch = 52.0 / n;
        int fill = ARGB(255, 44, 38, 34);
        if (white)
            fill = ARGB(255, 232, 223, 204);
        for (int i = 0; i < n; i++)
        {
            Widget bar = MakeLayout(LAYOUT_BWTINT, stack, "OZG_BWTint");
            if (!bar)
                return;
            bar.SetColor(fill);
            bar.SetPos(0, (52 - (i + 1) * pitch) * m_K);
            bar.SetSize(64 * m_K, (pitch - 2) * m_K);
            bar.Show(true);
        }
    }

    protected void BNPaintActions()
    {
        bool sl = BWPlaying() && m_V.BoardSleights == 1;
        BWShow("OZG_BSl", sl);
        if (sl)
            BWPaintSleights();
        string left = "";
        string right = "";
        string leftKey = "STR_OZG_BWIN_DRAW";
        string rightKey = "STR_OZG_BWIN_RESIGN";
        if (BWPlaying() && m_BOwn)
        {
            if (BWButton("accept"))
            {
                left = "accept";
                leftKey = "STR_OZG_BOARD_BTN_ACCEPT";
                right = "decline";
                rightKey = "STR_OZG_BOARD_BTN_DECLINE";
            }
            else
            {
                if (BWButton("draw"))
                    left = "draw";
                if (BWButton("resign"))
                    right = "resign";
            }
        }
        BWShow("OZG_BBtnDraw", left != "");
        BWShow("OZG_BBtnResign", right != "");
        BWSetText("OZG_BBtnDrawText", Tr(leftKey));
        BWSetText("OZG_BBtnResignText", Tr(rightKey));
        m_BWDrawMove = left;
        m_BWResignMove = right;
        BWPaintHostRow();
    }

    // The board: the checkers on their points, the bar, the counts, what may be picked,
    // the dice of the throw.
    protected void BNPaintField()
    {
        ImageWidget board = ImageWidget.Cast(BW("OZG_BBoard"));
        if (board)
        {
            board.LoadImageFile(0, "OpenZone_Games/gui/boards/ozg_board_win_nardy_co.paa");
            board.SetImage(0);
        }
        if (!m_BPub)
            return;
        int plain = ARGB(255, 255, 255, 255);
        array<string> steps = new array<string>();
        BNSteps(steps);
        // where the picked disc may go
        array<int> targets = new array<int>();
        array<int> froms = new array<int>();
        for (int s = 0; s < steps.Count(); s++)
        {
            int f;
            int t;
            BNEnds(steps[s], f, t);
            if (froms.Find(f) < 0)
                froms.Insert(f);
            if (f == m_BNSel && targets.Find(t) < 0)
                targets.Insert(t);
        }
        for (int point = 1; point <= 24; point++)
        {
            int c = m_BNPts[point - 1];
            int n = Math.AbsInt(c);
            int col;
            bool top;
            BNWhere(point, col, top);
            float px = BNColX(col);
            bool picked = point == m_BNSel;
            bool target = targets.Find(point) >= 0;
            bool firstSl = m_BWSl != "" && m_BWSlFirst == point;
            // a lit point: picked, a target, a sleight's first
            if (picked || target || firstSl)
            {
                float my = BN_Y + 880 - BN_EDGE - 323;
                if (top)
                    my = BN_Y + BN_EDGE;
                int bg = ARGB(26, 231, 194, 122);
                if (target)
                    bg = ARGB(46, 231, 194, 122);
                BWTint(BW_FIELD, px - BN_X, my - BN_Y, 60, 323, 2, bg);
                BWRing(BW_FIELD, px - BN_X, my - BN_Y, 60, 323, 2, 3, ARGB(179, 231, 194, 122));
            }
            float step = BN_CK;
            if (n > 5)
                step = (318 - BN_CK) / (n - 1);
            float cx = px + (BN_PW - BN_CK) / 2;
            bool white = c > 0;
            for (int k = 0; k < n; k++)
            {
                float cy = BN_Y + 880 - BN_EDGE - 2 - BN_CK - k * step;
                if (top)
                    cy = BN_Y + BN_EDGE + 2 + k * step;
                int key = -1;
                if (k == n - 1)
                    key = BN_KEY + point;
                BWLay(BNTop(white, true), key, cx - BN_X, cy - BN_Y + 3, BN_CK, BN_CK, 10 + k * 2, plain, 1, false);
                BWLay(BNTop(white, false), key, cx - BN_X, cy - BN_Y, BN_CK, BN_CK, 11 + k * 2, plain, 1, true);
                if (picked && k == n - 1)
                    BWPic(BW_FIELD, BW_TEX + "ozg_ring6_ca.paa", cx - BN_X - 3, cy - BN_Y - 3, BN_CK + 6, BN_CK + 6, 12 + k * 2, ARGB(255, 231, 194, 122));
            }
            if (n > 5)
            {
                float by = BN_Y + 880 - BN_EDGE - 2 - BN_CK - 4 * step + 16;
                if (top)
                    by = BN_Y + BN_EDGE + 2 + 4 * step + 16;
                BNBadge(n, cx + 12 - BN_X, by - BN_Y);
            }
            // a dot where a move or a sleight may land
            bool dot = target || BNSlCandidate(point);
            if (dot)
            {
                float dy = BN_Y + 880 - BN_EDGE - 360 + Math.Max(4, 360 - 34 - n * BN_CK);
                if (top)
                    dy = BN_Y + BN_EDGE + Math.Min(330, 10 + n * BN_CK);
                BWPic(BW_FIELD, BW_TEX + "ozg_disc_ca.paa", px + 15 - BN_X, dy - 3 - BN_Y, 30, 30, 50, ARGB(153, 20, 12, 6));
                BWPic(BW_FIELD, BW_TEX + "ozg_disc_ca.paa", px + 18 - BN_X, dy - BN_Y, 24, 24, 51, ARGB(235, 231, 194, 122));
            }
        }
        // the bar (short nardy): white from the middle down, black up
        float barX = BN_X + BN_EDGE + BN_HALF + BN_BAR / 2 - BN_CK / 2;
        int i;
        for (i = 0; i < m_BNBarW; i++)
        {
            float wy = BN_Y + 470 + i * 34;
            if (m_BFlip)
                wy = BN_Y + 356 - i * 34;
            int wKey = -1;
            if (i == m_BNBarW - 1)
                wKey = BN_KEY + 25;
            BWLay(BNTop(true, false), wKey, barX - BN_X, wy - BN_Y, BN_CK, BN_CK, 30 + i, plain, 1, true);
        }
        for (i = 0; i < m_BNBarB; i++)
        {
            float ky = BN_Y + 356 - i * 34;
            if (m_BFlip)
                ky = BN_Y + 470 + i * 34;
            int bKey = -1;
            if (i == m_BNBarB - 1)
                bKey = BN_KEY + 26;
            BWLay(BNTop(false, false), bKey, barX - BN_X, ky - BN_Y, BN_CK, BN_CK, 30 + i, plain, 1, true);
        }
        // a disc borne off flies to its tray and goes as it lands there
        OZG_PieceFlight borne = BWFlightTo(BN_KEY);
        float ox;
        float oy;
        if (borne && BNTraySpot(m_BNOffWhite, ox, oy))
        {
            int at = m_BWPieceW.Count();
            BWLay(BNTop(m_BNOffWhite, false), BN_KEY, ox, oy, BN_CK, BN_CK, 40, plain, 1, true);
            if (at < m_BWPieceW.Count())
                BWFadeOne(at, 0, borne.Seconds() - BW_TURN, BW_FADE);
        }
        BNPaintDice();
    }

    // ------------------------------------------------------------ the disc flying

    // How many discs of a colour a point's count holds (White up, Black down).
    protected int BNOwn(int count, bool white)
    {
        if (white && count > 0)
            return count;
        if (!white && count < 0)
            return -count;
        return 0;
    }

    // The step the last view brought flies (OZG_Flights.c): its disc from where it
    // stood to where it stands, a disc it hit from there to the bar as it lands, a disc
    // borne off into its tray. Nothing flies when the position does not show that step
    // (a sleight, two steps in one view).
    protected void BNPlanFlight(OZG_NardyBoard was)
    {
        BWAnimClear();
        int from;
        int to;
        BNEnds(m_BPub.Last, from, to);
        if (from < 0 || to < 0)
            return;
        bool white = true;
        float fx;
        float fy;
        if (from == OZG_NardyConst.BAR_POS)
        {
            if (m_BNBarW == was.Bar[0] - 1)
                white = true;
            else if (m_BNBarB == was.Bar[1] - 1)
                white = false;
            else
                return;
            int barWas = was.Bar[1];
            if (white)
                barWas = was.Bar[0];
            BNBarSpot(white, barWas - 1, fx, fy);
        }
        else
        {
            int had = was.Pts[from - 1];
            if (had == 0)
                return;
            white = had > 0;
            if (BNOwn(had, white) - BNOwn(m_BNPts[from - 1], white) != 1)
                return;
            int n0 = Math.AbsInt(had);
            BNDiscSpot(from, n0 - 1, n0, fx, fy);
        }
        float tx;
        float ty;
        int key = BN_KEY;
        if (to == 0)
        {
            int offWas = was.Off[1];
            int offNow = m_BNOffB;
            if (white)
            {
                offWas = was.Off[0];
                offNow = m_BNOffW;
            }
            if (offNow != offWas + 1 || !BNTraySpot(white, tx, ty))
                return;
            m_BNOffWhite = white;
        }
        else
        {
            int has = m_BNPts[to - 1];
            if (BNOwn(has, white) != BNOwn(was.Pts[to - 1], white) + 1)
                return;
            int n1 = Math.AbsInt(has);
            BNDiscSpot(to, n1 - 1, n1, tx, ty);
            key = BN_KEY + to;
        }
        OZG_PieceFlight f = new OZG_PieceFlight();
        f.Key = key;
        f.Through(fx - tx, fy - ty);
        f.Through(0, 0);
        m_BWFly.Insert(f);
        // short nardy: a lone disc of the other side hit there goes to the bar
        if (to > 0 && BNOwn(was.Pts[to - 1], !white) == 1)
        {
            int barNow = m_BNBarW;
            int barBefore = was.Bar[0];
            int hitKey = BN_KEY + 25;
            if (white)
            {
                barNow = m_BNBarB;
                barBefore = was.Bar[1];
                hitKey = BN_KEY + 26;
            }
            if (barNow == barBefore + 1)
            {
                float hx;
                float hy;
                float bx;
                float by;
                BNDiscSpot(to, 0, 1, hx, hy);
                BNBarSpot(!white, barNow - 1, bx, by);
                OZG_PieceFlight hit = new OZG_PieceFlight();
                hit.Key = hitKey;
                hit.Wait = f.Seconds() - BW_TURN;
                hit.Through(hx - bx, hy - by);
                hit.Through(0, 0);
                m_BWFly.Insert(hit);
            }
        }
        m_BWAnimT = 0;
        m_BWAnimOn = true;
    }

    // Where the disc `k` (from the board's edge) of a stack of `n` on `point` lies: its
    // corner, units of the field.
    protected void BNDiscSpot(int point, int k, int n, out float x, out float y)
    {
        int col;
        bool top;
        BNWhere(point, col, top);
        float step = BN_CK;
        if (n > 5)
            step = (318 - BN_CK) / (n - 1);
        x = BNColX(col) + (BN_PW - BN_CK) / 2 - BN_X;
        y = 880 - BN_EDGE - 2 - BN_CK - k * step;
        if (top)
            y = BN_EDGE + 2 + k * step;
    }

    // Where the disc `i` of a colour lies on the bar (White from the middle down, Black
    // up; the other way round for the seat that plays Black).
    protected void BNBarSpot(bool white, int i, out float x, out float y)
    {
        x = BN_EDGE + BN_HALF + BN_BAR / 2 - BN_CK / 2;
        bool down = white != m_BFlip;
        y = 356 - i * 34;
        if (down)
            y = 470 + i * 34;
    }

    // Where a disc borne off lands in its tray (this player's right, the other side's
    // beside it), in the field's units; false when the tray is not drawn.
    protected bool BNTraySpot(bool white, out float x, out float y)
    {
        x = 0;
        y = 0;
        string name = "OZG_BOffBStack";
        if (white != m_BFlip)
            name = "OZG_BOffWStack";
        Widget stack = BW(name);
        Widget field = m_BWPoolParent[BW_FIELD];
        if (!stack || !field || m_K <= 0)
            return false;
        float sx;
        float sy;
        float ox;
        float oy;
        stack.GetScreenPos(sx, sy);
        field.GetScreenPos(ox, oy);
        x = (sx - ox) / m_K + 32 - BN_CK / 2;
        y = (sy - oy) / m_K + 26 - BN_CK / 2;
        return true;
    }

    protected int m_BNBadgesUsed;

    // How many discs a crowded point holds: a dark pill with the number.
    protected void BNBadge(int n, float x, float y)
    {
        if (!m_BNBadges)
            m_BNBadges = new array<Widget>();
        Widget b;
        if (m_BNBadgesUsed < m_BNBadges.Count())
        {
            b = m_BNBadges[m_BNBadgesUsed];
        }
        else
        {
            b = MakeLayout("OpenZone_Games/gui/layouts/ozg_bwbadge.layout", m_BWPoolParent[BW_FIELD], "OZG_BWBadge");
            if (!b)
                return;
            m_BNBadges.Insert(b);
        }
        m_BNBadgesUsed++;
        TextWidget t = TextWidget.Cast(b.FindAnyWidget("OZG_BWBadgeText"));
        if (t)
            t.SetText(n.ToString());
        b.SetSort(60);
        b.SetPos(x * m_K, y * m_K);
        b.Show(true);
    }

    // The dice of the throw: on the board's right half, those played dim -- or in the
    // can, at its mouth, unseen. Each in its own look, by the seat that threw it and its
    // place among that seat's two (a red one swapped in lies red on the board), with what
    // this player knows of it.
    protected void BNPaintDice()
    {
        array<int> thrown = new array<int>();
        array<int> left = new array<int>();
        OZG_DiceText.Parse(m_BPub.Dice, thrown);
        OZG_DiceText.Parse(m_BPub.DiceLeft, left);
        bool out2 = BNDiceOut() && thrown.Count() > 0;
        int used = 4 - left.Count();
        if (thrown.Count() < 2 || thrown[0] != thrown[1])
            used = thrown.Count() - left.Count();
        for (int i = 0; i < 2; i++)
        {
            int dieSeat = m_BNCanSeat;
            int diePlace = i;
            bool told = m_BPub.DiceSeats && m_BPub.DiceAt && i < m_BPub.DiceSeats.Count() && i < m_BPub.DiceAt.Count();
            if (told && out2)
            {
                dieSeat = m_BPub.DiceSeats[i];
                diePlace = m_BPub.DiceAt[i];
            }
            if (dieSeat < 0)
                continue;
            OZG_DTDie d = DTDieOf(DTDieId(dieSeat, diePlace));
            if (!d)
                continue;
            d.m_MoveLen = 0.5;
            bool lies = out2 && i < thrown.Count() && !DTHeld(dieSeat, diePlace);
            if (!lies)
            {
                if (d.m_Fresh)
                    DTDieFace(d, 0, DTLookAt(dieSeat, diePlace, false), 62, false);
                DTDieGo(d, 127, 323, 62 * 0.3, 0, 0, 0);
                continue;
            }
            int v = thrown[i];
            bool spent;
            if (thrown.Count() >= 2 && thrown[0] == thrown[1])
                spent = used >= (i + 1) * 2;
            else
                spent = left.Find(v) < 0;
            // a throw that lies only to be seen (no step to make) is not dimmed
            if (m_BPub.Thrown != 1)
                spent = false;
            float alpha = 1;
            if (spent)
                alpha = 0.38;
            string look = DTLookAt(dieSeat, diePlace, true);
            int mark = DTMarkAt(dieSeat, diePlace, true);
            DTDieFace(d, v, look, 62, false);
            DTDieMarked(d, mark, 0, false);
            DTDieGo(d, 951 + i * 78, 449, 62, 0, alpha, 0);
            if (d.m_Root)
                d.m_Root.SetSort(71);
        }
    }

    // ------------------------------------------------------------ sleight of hand at nardy

    protected bool BNSlCandidate(int point)
    {
        if (m_BWSl == "" || point < 1 || point > 24)
            return false;
        int n = Math.AbsInt(m_BNPts[point - 1]);
        if (m_BWSl == OZG_DuelConst.S_OFF)
            return n > 0;
        if (m_BWSl == OZG_DuelConst.S_MOVE)
        {
            if (m_BWSlFirst < 0)
                return n > 0;
            return point != m_BWSlFirst;
        }
        if (m_BWSl == OZG_DuelConst.S_SWAP)
            return n == 1 && point != m_BWSlFirst;
        if (m_BWSl == OZG_DuelConst.S_BACK)
            return m_BNSlWho != "";
        return false;
    }

    protected void BNSlClick(int point)
    {
        if (!BNSlCandidate(point))
            return;
        string p = point.ToString();
        if (m_BWSl == OZG_DuelConst.S_OFF)
        {
            BWSlSend(OZG_DuelConst.S_OFF + ":" + p + ":-");
            return;
        }
        if (m_BWSl == OZG_DuelConst.S_BACK)
        {
            BWSlSend(OZG_DuelConst.S_BACK + ":" + m_BNSlWho + ":" + p);
            m_BNSlWho = "";
            return;
        }
        if (m_BWSlFirst < 0)
        {
            m_BWSlFirst = point;
            if (m_BWSl == OZG_DuelConst.S_MOVE)
                BWSay(Tr("STR_OZG_BWIN_SL_NHINT_MOVE2"), 1);
            else
                BWSay(Tr("STR_OZG_BWIN_SL_NHINT_SWAP2"), 1);
            BoardWinPaint();
            return;
        }
        BWSlSend(m_BWSl + ":" + m_BWSlFirst.ToString() + ":" + p);
    }

    // ------------------------------------------------------------ clicks at nardy

    // The board's clicks and nardy's own buttons; false for what the board window takes.
    override protected bool BNClick(string n)
    {
        // the swap's button and its window: while it is open nothing under it is pressed
        if (DTClick(n))
            return true;
        if (n == "OZG_BHit")
        {
            float x;
            float y;
            PointerAt(x, y);
            int point = BNPointAt(x, y);
            if (m_BWSl != "")
            {
                BNSlClick(point);
                return true;
            }
            BNPointClick(point);
            return true;
        }
        if (n == "OZG_BBtnThrow" || n == "OZG_BCanHit")
        {
            if (BWButton(OZG_NardyConst.M_THROW) && !DTBusy())
            {
                m_DTSwapOpen = false;
                m_DTPickOpen = false;
                Play(OZG_NardyConst.M_THROW);
            }
            return true;
        }
        if (n == "OZG_BOffW")
        {
            if (m_BWSl == OZG_DuelConst.S_BACK)
            {
                m_BNSlWho = "w";
                if (m_BFlip)
                    m_BNSlWho = "b";
                BWSay(Tr("STR_OZG_BWIN_SL_NHINT_BACK2"), 1);
                BoardWinPaint();
                return true;
            }
            BNPlayTo(0);
            return true;
        }
        if (n == "OZG_BBtnDice")
        {
            if (m_V.IsHost == 1 && !BWPlaying())
                NextVariant();
            return true;
        }
        return false;
    }

    // A point clicked: the move there of the disc picked, else the disc there picked.
    protected void BNPointClick(int point)
    {
        if (point < 0)
        {
            m_BNSel = -1;
            BoardWinPaint();
            return;
        }
        if (m_BNSel >= 0 && BNPlayTo(point))
            return;
        array<string> steps = new array<string>();
        BNSteps(steps);
        m_BNSel = -1;
        for (int i = 0; i < steps.Count(); i++)
        {
            int from;
            int to;
            BNEnds(steps[i], from, to);
            if (from == point)
                m_BNSel = point;
        }
        BoardWinPaint();
    }

    // The step of the disc picked to `to` (0: off), the first of the dice that make it.
    protected bool BNPlayTo(int to)
    {
        array<string> steps = new array<string>();
        BNSteps(steps);
        for (int i = 0; i < steps.Count(); i++)
        {
            int from;
            int there;
            BNEnds(steps[i], from, there);
            if (from == m_BNSel && there == to)
            {
                m_BNSel = -1;
                Play(steps[i]);
                return true;
            }
        }
        return false;
    }
}
