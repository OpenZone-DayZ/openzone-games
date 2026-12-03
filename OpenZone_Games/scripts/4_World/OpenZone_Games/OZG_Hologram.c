// What the mod adds to the game's hologram, FOR ITS OWN PROJECTION ONLY.
//
// 1. The mat's box is the mod's: 0.5 by 0.35 m and 3 cm thick, whatever the
//    model is.
// 2. The water check is answered by the mod: sea level and water depth at the
//    four corners, without the surface test that refuses a dry desk (measured
//    2026-11-23 on StaticObj_Furniture_office_desk).
// 3. Two refusals of its own: another place too close, and fewer than two
//    seats.
// 4. The reason is kept, as a string table key: a client shows it while
//    aiming, the server says it when it disagrees with the placer's client.
//
// WHAT A CLIENT'S FRAME PAYS (measured 2026-12-02, docs/measurements). Inside a
// heavy building the game's own checks are 1 to 2.5 ms, and the game asks them
// every frame; the ring of seats is 17 to 90 ms. So a client asks the game's
// checks of this projection eight times a second while it moves and twice while
// it stands, remembers which one refused instead of asking them all again for
// the reason, and counts the seats only where the projection has come to rest,
// a little of a frame at a time.
modded class Hologram
{
    protected static const int   OZG_JUDGE_MS   = 120;
    protected static const int   OZG_STILL_MS   = 500;
    protected static const int   OZG_REST_MS    = 300;
    protected static const float OZG_REST_SLACK = 0.03;
    // Two milliseconds of a frame (10000 ticks each).
    protected static const int   OZG_RING_TICKS = 20000;

    // The seats of the spot m_OZG_RingAt; null while they are not counted.
    protected ref OZG_RingResult m_OZG_Ring;
    protected ref OZG_Ring m_OZG_Count;
    protected vector m_OZG_RingAt;
    protected int m_OZG_RingMode;
    protected int m_OZG_RingWhen;
    protected bool m_OZG_Told;
    // When and where the game's checks were last asked, what they refused with
    // ("" for an accepted spot), and the refusal of a dear one of them, noted
    // as it answered.
    protected int m_OZG_JudgedAt;
    protected vector m_OZG_JudgedPos;
    protected vector m_OZG_JudgedTurn;
    protected string m_OZG_GameNo;
    protected string m_OZG_CheckNo;

    bool OZG_IsMine()
    {
        return m_Projection && m_Projection.IsInherited(OZG_PlacePlacing);
    }

    // The ring the last judgement ran, for whoever makes the place.
    OZG_RingResult OZG_LastRing()
    {
        return m_OZG_Ring;
    }

    override protected void GetProjectionCollisionBox(out vector min_max[2])
    {
        if (OZG_IsMine())
        {
            min_max[0] = Vector(-OZG_Const.MAT_HALF_X, 0, -OZG_Const.MAT_HALF_Z);
            min_max[1] = Vector(OZG_Const.MAT_HALF_X, OZG_Const.MAT_HEIGHT, OZG_Const.MAT_HALF_Z);
            return;
        }
        super.GetProjectionCollisionBox(min_max);
    }

    protected bool OZG_Noted(bool no, string why)
    {
        if (no)
            m_OZG_CheckNo = why;
        return no;
    }

    override bool IsCollidingBBox(ItemBase action_item = null)
    {
        return OZG_Noted(super.IsCollidingBBox(action_item), OZG_Const.LAY_NO_WAY);
    }

    override bool IsCollidingGeometryProxy(ItemBase action_item = null)
    {
        return OZG_Noted(super.IsCollidingGeometryProxy(action_item), OZG_Const.LAY_NO_WAY);
    }

    override bool IsClippingRoof()
    {
        return OZG_Noted(super.IsClippingRoof(), OZG_Const.LAY_NO_WAY);
    }

    override bool IsBaseViable()
    {
        return !OZG_Noted(!super.IsBaseViable(), OZG_Const.LAY_NO_BASE);
    }

    override bool IsInTerrain()
    {
        return OZG_Noted(super.IsInTerrain(), OZG_Const.LAY_NO_BASE);
    }

    override bool IsUnderwater()
    {
        if (!OZG_IsMine())
            return super.IsUnderwater();
        return OZG_Noted(OZG_InWater(), OZG_Const.LAY_NO_WATER);
    }

    protected bool OZG_InWater()
    {
        if (CfgGameplayHandler.GetDisableIsUnderwaterCheck())
            return false;

        vector c0 = m_Projection.CoordToParent(GetLeftCloseProjectionVector());
        vector c1 = m_Projection.CoordToParent(GetRightCloseProjectionVector());
        vector c2 = m_Projection.CoordToParent(GetLeftFarProjectionVector());
        vector c3 = m_Projection.CoordToParent(GetRightFarProjectionVector());
        float sea = g_Game.SurfaceGetSeaLevelMax() + 0.03;
        if (c0[1] < sea || c1[1] < sea)
            return true;
        if (c2[1] < sea || c3[1] < sea)
            return true;
        if (g_Game.GetWaterDepth(c0) > 0 || g_Game.GetWaterDepth(c1) > 0)
            return true;
        if (g_Game.GetWaterDepth(c2) > 0 || g_Game.GetWaterDepth(c3) > 0)
            return true;
        return false;
    }

    // Which of the game's own checks refused: the dear one that was noted as it
    // answered, or one of those that cost nothing to ask again.
    protected string OZG_GameWhy()
    {
        if (m_OZG_CheckNo != "")
            return m_OZG_CheckNo;
        if (!m_Player.CanPlaceItem(m_Projection))
            return OZG_Const.LAY_NO_PLAYER;
        if (IsFloating())
            return OZG_Const.LAY_NO_REACH;
        if (IsHidden())
            return OZG_Const.LAY_NO_PLAYER;
        if (IsCollidingPlayer())
            return OZG_Const.LAY_NO_WAY;
        if (IsCollidingGPlot())
            return OZG_Const.LAY_NO_WAY;
        if (IsCollidingAngle())
            return OZG_Const.LAY_NO_BASE;
        if (!HeightPlacementCheck())
            return OZG_Const.LAY_NO_HEIGHT;
        return OZG_Const.LAY_NO_PERMIT;
    }

    // The seats of the spot the projection is at. The server counts them at
    // once; a client once the projection has stood there for a moment, and it
    // sways with the camera while it stands.
    protected void OZG_CountSeats(vector p, int mode, bool server)
    {
        int now = GetGame().GetTime();
        float slack = OZG_REST_SLACK;
        if (server)
            slack = 0.01;
        if (m_OZG_RingMode != mode || vector.Distance(p, m_OZG_RingAt) >= slack)
        {
            m_OZG_Ring = null;
            m_OZG_Count = null;
            m_OZG_RingAt = p;
            m_OZG_RingMode = mode;
            m_OZG_RingWhen = now;
        }
        if (m_OZG_Ring)
            return;
        if (server)
        {
            m_OZG_Ring = OZG_Ring.Compute(p, mode, m_Player.GetPosition(), m_Projection);
            return;
        }
        if (now - m_OZG_RingWhen < OZG_REST_MS)
            return;
        if (!m_OZG_Count)
            m_OZG_Count = new OZG_Ring(p, mode, m_Player.GetPosition(), m_Projection);
        if (m_OZG_Count.OZG_Work(OZG_RING_TICKS))
        {
            m_OZG_Ring = m_OZG_Count.OZG_Result();
            m_OZG_Count = null;
        }
    }

    // The mod's own two refusals; "" when the spot is good or its seats are
    // not counted yet.
    protected string OZG_OwnWhy(int mode, bool server)
    {
        vector p = GetProjectionPosition();
        if (OZG_Place.NearOther(p, OZG_Cfg.Get().PlaceSpacing, null))
            return OZG_Const.LAY_NO_SPACING;
        OZG_CountSeats(p, mode, server);
        if (m_OZG_Ring && m_OZG_Ring.Count() < 2)
            return OZG_Const.LAY_NO_ROOM;
        return "";
    }

    // Client: whether the game's checks are to be asked in this frame.
    protected bool OZG_Due(int now)
    {
        vector p = GetProjectionPosition();
        vector turn = GetProjectionOrientation();
        int wait = OZG_STILL_MS;
        if (vector.Distance(p, m_OZG_JudgedPos) > 0.01 || vector.Distance(turn, m_OZG_JudgedTurn) > 2.0)
            wait = OZG_JUDGE_MS;
        if (m_OZG_JudgedAt != 0 && now - m_OZG_JudgedAt < wait)
            return false;
        m_OZG_JudgedAt = now;
        m_OZG_JudgedPos = p;
        m_OZG_JudgedTurn = turn;
        return true;
    }

    override void EvaluateCollision(ItemBase action_item = null)
    {
        if (!OZG_IsMine() || !m_Player)
        {
            super.EvaluateCollision(action_item);
            return;
        }

        bool server = GetGame().IsDedicatedServer();
        int mode = OZG_Aim.s_Mode;
        if (server)
            mode = OZG_Aim.ServerMode(m_Player);

        int now = GetGame().GetTime();
        if (server || OZG_Due(now))
        {
            m_OZG_CheckNo = "";
            m_OZG_GameNo = "";
            super.EvaluateCollision(action_item);
            if (IsColliding())
                m_OZG_GameNo = OZG_GameWhy();
        }

        string why = m_OZG_GameNo;
        if (why == "")
            why = OZG_OwnWhy(mode, server);

        // A comparison is worked out in a local first, never straight into a
        // field.
        bool refused = why != "";
        SetIsColliding(refused);

        if (server)
        {
            // The placer's client saw a good spot, or the deploy would not
            // have begun: the server says why it sees another, once.
            if (why != "" && !m_OZG_Told)
            {
                m_OZG_Told = true;
                PlayerIdentity id = m_Player.GetIdentity();
                if (id)
                    OZ_Rpc.Notice(id, OZG_Const.NOTICE_LAY, false, why);
                OZG_Log.Dbg("lay out refused by the server for " + OZG_Who.Uid(m_Player) + ": " + why);
            }
            return;
        }

        bool guessed = mode == OZG_Const.MODE_AUTO;
        OZG_Aim.s_Stamp = now;
        OZG_Aim.s_Refused = refused;
        OZG_Aim.s_Why = why;
        OZG_Aim.s_Seats = -1;
        OZG_Aim.s_Guessed = guessed;
        bool counted = why == "" || why == OZG_Const.LAY_NO_ROOM;
        if (counted && m_OZG_Ring)
        {
            OZG_Aim.s_Seats = m_OZG_Ring.Count();
            OZG_Aim.s_Layout = m_OZG_Ring.LayMode;
        }
    }
}
