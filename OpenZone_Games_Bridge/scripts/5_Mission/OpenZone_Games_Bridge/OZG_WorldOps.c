// The stand's doors into the world half of OpenZone Games: the ring at a spot,
// a place made by script, characters the server makes and the script moves
// for, and a session asked the way a client's window asks it.
//
// A stand tool, never published.
class OZG_WorldOps
{
    protected static int s_Puppets;

    protected static vector At(map<string, string> args, string key)
    {
        string text = OZG_VerbOps.Arg(args, key, "");
        if (text == "")
            return vector.Zero;
        return text.ToVector();
    }

    protected static string F2(float f)
    {
        float r = Math.Round(f * 100.0) / 100.0;
        return r.ToString();
    }

    protected static string B(bool on)
    {
        if (on)
            return "1";
        return "0";
    }

    protected static string P3(vector v)
    {
        return F2(v[0]) + " " + F2(v[1]) + " " + F2(v[2]);
    }

    // The first connected player.
    protected static PlayerBase FirstPlayer()
    {
        array<Man> men = new array<Man>();
        GetGame().GetPlayers(men);
        for (int i = 0; i < men.Count(); i++)
        {
            PlayerBase p = PlayerBase.Cast(men[i]);
            if (p && p.GetIdentity())
                return p;
        }
        return null;
    }

    // who=me is the first connected player, anything else an id.
    // Who(), for the other stand ops.
    static PlayerBase WhoOf(map<string, string> args, out string uid)
    {
        return Who(args, uid);
    }

    protected static PlayerBase Who(map<string, string> args, out string uid)
    {
        uid = OZG_VerbOps.Arg(args, "who", "me");
        if (uid == "me")
        {
            PlayerBase me = FirstPlayer();
            uid = OZG_Who.Uid(me);
            return me;
        }
        return OZG_Sessions.PlayerOf(uid);
    }

    // Who at a session: `who=dealer` is whoever deals its next deal by the
    // game's rules (since 2026-11-30 not always the host); else as Who.
    protected static PlayerBase WhoAt(OZG_Session s, map<string, string> args, out string uid)
    {
        if (OZG_VerbOps.Arg(args, "who", "me") != "dealer")
            return Who(args, uid);
        PlayerBase p = DealerBody(s);
        uid = "dealer";
        if (p)
            uid = OZG_Who.Uid(p);
        return p;
    }

    protected static OZG_Session Sess(map<string, string> args, out string detail)
    {
        string id = OZG_VerbOps.Arg(args, "id", "");
        OZG_Session s;
        if (id == "" || id == "0")
            s = OZG_Sessions.At(0);
        else if (id.Length() <= 2)
            s = OZG_Sessions.At(id.ToInt());
        else
            s = OZG_Sessions.ById(id);
        if (!s)
            detail = "no session '" + id + "'; " + OZG_Sessions.Describe();
        return s;
    }

    // ring at="x y z" [mode=0|1|2|3] [from="x y z"] [repeat=n]
    // The modes are OZG_Const.MODE_*: 0 the mod's guess, 1 standing, 2 on the
    // level of the mat, 3 sitting below it. A seat is said as
    // heading@distance/height over the mat.
    static bool OpRing(map<string, string> args, out string detail)
    {
        vector at = At(args, "at");
        if (at == vector.Zero)
        {
            PlayerBase me = FirstPlayer();
            if (!me)
            {
                detail = "ring: give at=\"x y z\"";
                return false;
            }
            at = me.GetPosition();
        }
        vector from = At(args, "from");
        if (from == vector.Zero)
            from = at + "1 0 0";
        int mode = OZG_VerbOps.Arg(args, "mode", "0").ToInt();
        int repeat = OZG_VerbOps.Arg(args, "repeat", "1").ToInt();
        if (repeat < 1)
            repeat = 1;

        OZG_RingResult ring;
        int t0 = TickCount(0);
        for (int i = 0; i < repeat; i++)
            ring = OZG_Ring.Compute(at, mode, from, null);
        int dt = TickCount(t0);
        float ms = dt / 10000.0;
        ms = ms / repeat;

        detail = "ring at " + P3(at) + " mode=" + mode.ToString() + " kind=" + ring.Kind.ToString();
        detail = detail + " lay=" + ring.LayMode.ToString();
        detail = detail + " raised=" + B(ring.Raised) + " floor=" + F2(ring.FloorY);
        detail = detail + " seats=" + ring.Count().ToString() + " ms=" + F2(ms) + " :";
        vector flat;
        for (int k = 0; k < ring.Seats.Count(); k++)
        {
            OZG_SeatSpot s = ring.Seats[k];
            flat = Vector(s.Xyz[0], at[1], s.Xyz[2]);
            detail = detail + " " + s.Heading.ToString() + "@" + F2(vector.Distance(flat, at));
            detail = detail + "/" + F2(s.Xyz[1] - at[1]);
        }
        return true;
    }

    // level at="x y z" to="x y z" [n=8] [up=0.3]: what the ring's floor reader
    // says along a line, n points from `at` towards `to`, each read from `up`
    // over at's height. A point is said as distance:road/ray/level, where road
    // is the game's road surface under the start, ray the first thing a ray
    // down meets (its height and class, "-" for nothing) and level what
    // OZG_Ring.LevelUnder answers.
    static bool OpLevel(map<string, string> args, out string detail)
    {
        vector at = At(args, "at");
        vector to = At(args, "to");
        if (at == vector.Zero || to == vector.Zero)
        {
            detail = "level: give at=\"x y z\" and to=\"x y z\"";
            return false;
        }
        int n = OZG_VerbOps.Arg(args, "n", "8").ToInt();
        if (n < 1)
            n = 1;
        if (n > 24)
            n = 24;
        float up = OZG_VerbOps.Arg(args, "up", "0.3").ToFloat();
        float top = at[1] + up;

        set<Object> seen = new set<Object>();
        vector cpos;
        vector cdir;
        int comp;
        vector from;
        vector down;
        float x;
        float z;
        float f;
        float road;
        float lvl;
        string ray;
        Object hit;
        detail = "level from " + F2(top) + ":";
        for (int i = 0; i < n; i++)
        {
            f = i;
            f = f / n;
            x = at[0] + (to[0] - at[0]) * f;
            z = at[2] + (to[2] - at[2]) * f;
            road = GetGame().SurfaceRoadY3D(x, top, z, RoadSurfaceDetection.UNDER);
            lvl = OZG_Ring.LevelUnder(x, top, z, null);

            from = Vector(x, top, z);
            down = Vector(x, top - 3.0, z);
            seen.Clear();
            ray = "-";
            if (DayZPhysics.RaycastRV(from, down, cpos, cdir, comp, seen, null, null, false, false, ObjIntersectGeom))
            {
                ray = F2(cpos[1]);
                if (seen.Count() > 0)
                {
                    hit = seen.Get(0);
                    if (hit)
                        ray = ray + "=" + hit.GetType();
                }
            }
            detail = detail + " " + F2(vector.Distance(Vector(x, at[1], z), at)) + ":" + F2(road);
            detail = detail + "/" + ray + "/" + F2(lvl);
        }
        return true;
    }

    // lay at="x y z" [mode=] [deck=class] [yaw=]: a place made by script.
    static bool OpLay(map<string, string> args, out string detail)
    {
        vector at = At(args, "at");
        if (at == vector.Zero)
        {
            detail = "lay: give at=\"x y z\"";
            return false;
        }
        int mode = OZG_VerbOps.Arg(args, "mode", "0").ToInt();
        string deck = OZG_VerbOps.Arg(args, "deck", "OZG_Deck_Classic");
        float yaw = OZG_VerbOps.Arg(args, "yaw", "0").ToFloat();
        vector from = At(args, "from");
        if (from == vector.Zero)
            from = at + "1 0 0";

        if (OZG_Place.NearOther(at, OZG_Cfg.Get().PlaceSpacing, null))
        {
            detail = "lay refused: " + OZG_Const.LAY_NO_SPACING;
            return true;
        }
        OZG_RingResult ring = OZG_Ring.Compute(at, mode, from, null);
        if (ring.Count() < 2)
        {
            detail = "lay refused: " + OZG_Const.LAY_NO_ROOM + " seats=" + ring.Count().ToString();
            return true;
        }
        OZG_Session s = OZG_Sessions.Make(deck, ring.LayMode, at, Vector(yaw, 0, 0), ring);
        if (!s)
        {
            detail = "lay: no place was made";
            return false;
        }
        // No hands lay this one out: its deck is made in it -- unless bare=1,
        // a place that lost its deck (gathering it makes a new one on the spot).
        if (OZG_VerbOps.Arg(args, "bare", "0") != "1")
            s.m_Place.OZG_MakeDeck(deck);
        s.Changed();
        detail = "laid " + s.Id() + " seats=" + ring.Count().ToString() + " kind=" + ring.Kind.ToString();
        return true;
    }

    static bool OpPlaces(out string detail)
    {
        detail = OZG_Sessions.Describe();
        for (int i = 0; i < OZG_Sessions.Count(); i++)
        {
            OZG_Session s = OZG_Sessions.At(i);
            if (s)
                detail = detail + " | " + i.ToString() + "=" + s.Id() + " st=" + s.m_R.St.ToString() + " busy=" + s.Busy().ToString();
        }
        return true;
    }

    static bool OpSess(map<string, string> args, out string detail)
    {
        OZG_Session s = Sess(args, detail);
        if (!s)
            return false;
        detail = s.Describe();
        return true;
    }

    // seats id=: where the seats are.
    static bool OpSeats(map<string, string> args, out string detail)
    {
        OZG_Session s = Sess(args, detail);
        if (!s)
            return false;
        detail = "seats " + s.Id() + ":";
        for (int i = 0; i < s.m_R.Seats.Count(); i++)
        {
            OZG_SeatRec r = s.m_R.Seats[i];
            detail = detail + " " + i.ToString() + "=" + P3(r.Where()) + "/" + r.St.ToString();
            if (r.Uid != "")
                detail = detail + "/" + r.Uid;
        }
        return true;
    }

    // puppet id= seat=: a character made at a seat and seated on it.
    static bool OpPuppet(map<string, string> args, out string detail)
    {
        OZG_Session s = Sess(args, detail);
        if (!s)
            return false;
        int no = OZG_VerbOps.Arg(args, "seat", "0").ToInt();
        if (no < 0 || no >= s.m_R.Seats.Count())
        {
            detail = "puppet: no seat " + no.ToString();
            return false;
        }
        vector at = s.m_R.Seats[no].Where();
        string type = OZG_VerbOps.Arg(args, "type", "SurvivorM_Mirek");
        PlayerBase body = PlayerBase.Cast(GetGame().CreateObjectEx(type, at, ECE_PLACE_ON_SURFACE));
        if (!body)
        {
            detail = "puppet: " + type + " was not made";
            return false;
        }
        body.SetPosition(at);
        body.SetAllowDamage(false);
        s_Puppets++;
        string uid = "puppet" + s_Puppets.ToString();
        string name = OZG_VerbOps.Arg(args, "name", "Puppet " + s_Puppets.ToString());
        OZG_Who.Fake(body, uid, name);

        string why;
        bool sat = s.Sit(body, no, why);
        detail = uid + " made at seat " + no.ToString() + " sat=" + B(sat);
        if (!sat)
            detail = detail + " (" + why + ")";
        return true;
    }

    // doll at="x y z" what=<class> [yaw=] [type=] [name=]: a character of nobody's, standing
    // with a thing in the hands: an action done AS it (world_action, subject=its type) is
    // seen as another player's is. A type of its own for each doll, or the first is taken.
    static bool OpDoll(map<string, string> args, out string detail)
    {
        vector at = At(args, "at");
        string what = OZG_VerbOps.Arg(args, "what", "");
        if (at == vector.Zero || what == "")
        {
            detail = "doll: at=<x y z> what=<class>";
            return false;
        }
        string type = OZG_VerbOps.Arg(args, "type", "SurvivorM_Boris");
        PlayerBase body = PlayerBase.Cast(GetGame().CreateObjectEx(type, at, ECE_PLACE_ON_SURFACE));
        if (!body)
        {
            detail = "doll: " + type + " was not made";
            return false;
        }
        body.SetPosition(at);
        float yaw = OZG_VerbOps.Arg(args, "yaw", "0").ToFloat();
        body.SetOrientation(Vector(yaw, 0, 0));
        body.SetAllowDamage(false);
        body.GetInventory().CreateInInventory("HuntingJacket_Autumn");
        body.GetInventory().CreateInInventory("Jeans_Blue");
        body.GetInventory().CreateInInventory("HikingBoots_Brown");
        s_Puppets++;
        string uid = "puppet" + s_Puppets.ToString();
        string name = OZG_VerbOps.Arg(args, "name", "Doll " + s_Puppets.ToString());
        OZG_Who.Fake(body, uid, name);
        GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(OZG_WorldOps.HoldMake, 400, false, body, what);
        detail = uid + " (" + type + ") at " + P3(body.GetPosition()) + ", " + what + " coming";
        return true;
    }

    // move who= at="x y z": a character is put somewhere.
    static bool OpMove(map<string, string> args, out string detail)
    {
        string uid;
        PlayerBase p = Who(args, uid);
        if (!p)
        {
            detail = "move: nobody is '" + uid + "'";
            return false;
        }
        vector at = At(args, "at");
        p.SetPosition(at);
        detail = uid + " at " + P3(p.GetPosition());
        return true;
    }

    // An ask made later (ask ... after=<ms>): a shot of the window can then be
    // taken while what it starts is on its way, the bridge answering a command
    // later than a card flies.
    static void AskLater(string placeId, string uid, string what, string move, string how, string stack)
    {
        OZG_Session s = OZG_Sessions.ById(placeId);
        PlayerBase p = OZG_Sessions.PlayerOf(uid);
        if (!s || !p)
        {
            OZG_Log.Info("stand: a later ask " + what + " found no session or nobody");
            return;
        }
        OZG_WAsk ask = new OZG_WAsk();
        ask.PlaceId = placeId;
        ask.Move = move;
        ask.How = how;
        ask.Stack = stack;
        string why = s.Ask(p, what, ask);
        if (why == "")
            why = "ok";
        OZG_Log.Info("stand: a later ask " + what + " by " + uid + ": " + why);
    }

    // ask id= who= ask=<op> [seat=] [move=] [how=] [opt=] [val=] [pose=]
    // [stack=] [after=<ms>]
    static bool OpAsk(map<string, string> args, out string detail)
    {
        OZG_Session s = Sess(args, detail);
        if (!s)
            return false;
        string uid;
        PlayerBase p = WhoAt(s, args, uid);
        if (!p)
        {
            detail = "ask: nobody is '" + uid + "'";
            return false;
        }
        string what = OZG_VerbOps.Arg(args, "ask", "");
        int after = OZG_VerbOps.Arg(args, "after", "0").ToInt();
        if (after > 0)
        {
            string move = OZG_VerbOps.Arg(args, "move", "");
            string how = OZG_VerbOps.Arg(args, "how", "");
            string stack = OZG_VerbOps.Arg(args, "stack", "");
            GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(AskLater, after, false, s.Id(), uid, what, move, how, stack);
            detail = "ask " + what + " by " + uid + " in " + after.ToString() + " ms";
            return true;
        }
        OZG_WAsk ask = new OZG_WAsk();
        ask.PlaceId = s.Id();
        ask.SeatNo = OZG_VerbOps.Arg(args, "seat", "-1").ToInt();
        ask.Move = OZG_VerbOps.Arg(args, "move", "");
        ask.How = OZG_VerbOps.Arg(args, "how", "");
        ask.OptId = OZG_VerbOps.Arg(args, "opt", "");
        ask.OptValue = OZG_VerbOps.Arg(args, "val", "");
        ask.PoseNo = OZG_VerbOps.Arg(args, "pose", "0").ToInt();
        ask.Stack = OZG_VerbOps.Arg(args, "stack", "");
        ask.CardKey = OZG_VerbOps.Arg(args, "key", "");

        if (what == OZG_Const.OP_FOLD)
        {
            if (!s.IsHost(uid))
            {
                detail = "refused " + OZG_Const.SAY_NOT_HOST;
                return true;
            }
            OZG_Sessions.Fold(s, p, OZG_Const.SAY_FOLDED);
            detail = "folded; " + OZG_Sessions.Describe();
            return true;
        }

        string why = s.Ask(p, what, ask);
        if (why != "")
        {
            detail = "refused " + why;
            return true;
        }
        detail = "ok; " + s.Describe();
        return true;
    }

    // sit id= who= [seat=n]: straight onto a seat, or the action on the place.
    static bool OpSit(map<string, string> args, out string detail)
    {
        OZG_Session s = Sess(args, detail);
        if (!s)
            return false;
        string uid;
        PlayerBase p = Who(args, uid);
        if (!p)
        {
            detail = "sit: nobody is '" + uid + "'";
            return false;
        }
        int no = OZG_VerbOps.Arg(args, "seat", "-1").ToInt();
        if (no < 0)
        {
            s.SitAction(p);
            detail = "sit action for " + uid + "; " + s.Describe();
            return true;
        }
        if (OZG_VerbOps.Arg(args, "put", "1") == "1")
            p.SetPosition(s.m_R.Seats[no].Where());
        string why;
        bool sat = s.Sit(p, no, why);
        detail = "sat=" + B(sat);
        if (!sat)
            detail = detail + " (" + why + ")";
        detail = detail + "; " + s.Describe();
        return true;
    }

    // ticks n=: the mod's clock run forward.
    static bool OpTicks(map<string, string> args, out string detail)
    {
        int n = OZG_VerbOps.Arg(args, "n", "1").ToInt();
        for (int i = 0; i < n; i++)
            OZG_Sessions.Tick();
        detail = "ticked " + n.ToString() + "; " + OZG_Sessions.Describe();
        return true;
    }

    // gather id= who=: the action "Gather the deck".
    static bool OpGather(map<string, string> args, out string detail)
    {
        OZG_Session s = Sess(args, detail);
        if (!s)
            return false;
        string uid;
        PlayerBase p = Who(args, uid);
        OZG_Sessions.GatherAction(s.m_Place, p);
        detail = "gather by " + uid + "; " + OZG_Sessions.Describe();
        return true;
    }

    // hand id= seat=: a seat's own half of the view, and how long the texts are.
    static bool OpHand(map<string, string> args, out string detail)
    {
        OZG_Session s = Sess(args, detail);
        if (!s)
            return false;
        if (!s.m_Game)
        {
            detail = "hand: no game";
            return true;
        }
        int no = OZG_VerbOps.Arg(args, "seat", "0").ToInt();
        string own = s.m_Game.SeatView(no);
        string shared = s.m_Game.PublicView();
        detail = "pub=" + shared.Length().ToString() + "B lf=" + shared.IndexOf("\n").ToString();
        detail = detail + " own=" + own.Length().ToString() + "B: " + own;
        return true;
    }

    // chat text="!ozg ...": a chat command as the first connected player
    // would have typed it.
    static bool OpChat(map<string, string> args, out string detail)
    {
        PlayerBase me = FirstPlayer();
        if (!me)
        {
            detail = "chat: nobody is connected";
            return false;
        }
        string text = OZG_VerbOps.Arg(args, "text", "!ozg");
        OZG_Bots.OnChat(OZG_Who.Name(me), text);
        detail = "said '" + text + "' as " + OZG_Who.Name(me) + "; " + OZG_Sessions.Describe();
        return true;
    }

    // bots id= n= [on=0|1]: bots on a session's free seats, playing or waiting.
    static bool OpBots(map<string, string> args, out string detail)
    {
        string on = OZG_VerbOps.Arg(args, "on", "1");
        bool playing = on == "1";
        OZG_Bots.s_On = playing;
        int n = OZG_VerbOps.Arg(args, "n", "0").ToInt();
        string names = "";
        if (n > 0)
        {
            OZG_Session s = Sess(args, detail);
            if (!s)
                return false;
            for (int i = 0; i < n; i++)
            {
                string name = OZG_Bots.Seat(s);
                if (name == "")
                    break;
                names = names + " " + name;
            }
        }
        detail = "bots on=" + on + " seated:" + names;
        return true;
    }

    // auto id= n=: up to n moves played for whoever the game waits for, people
    // and bots alike -- a game played out to its end in one call.
    static bool OpAuto(map<string, string> args, out string detail)
    {
        OZG_Session s = Sess(args, detail);
        if (!s)
            return false;
        int n = OZG_VerbOps.Arg(args, "n", "20").ToInt();
        int made = 0;
        for (int i = 0; i < n; i++)
        {
            if (!s.m_Game || s.m_R.St != OZG_Const.ST_PLAYING)
                break;
            bool moved = false;
            for (int k = 0; k < s.m_R.Seats.Count(); k++)
            {
                OZG_SeatRec seat = s.m_R.Seats[k];
                if (seat.Uid == "" || !s.m_Game.Waits(k))
                    continue;
                string move = OZG_Bots.Choose(s.m_Game, k);
                PlayerBase body = OZG_Sessions.PlayerOf(seat.Uid);
                if (move == "" || !body)
                    continue;
                OZG_WAsk ask = new OZG_WAsk();
                ask.PlaceId = s.Id();
                ask.Move = move;
                if (s.Ask(body, OZG_Const.OP_ACT, ask) == "")
                {
                    moved = true;
                    made++;
                    break;
                }
            }
            if (!moved)
                break;
        }
        detail = "played " + made.ToString() + "; " + s.Describe();
        return true;
    }

    // face who= id=: where a player faces, and the facing of his seat.
    static bool OpFace(map<string, string> args, out string detail)
    {
        string uid;
        PlayerBase p = Who(args, uid);
        if (!p)
        {
            detail = "face: nobody is '" + uid + "'";
            return false;
        }
        detail = uid + " faces " + F2(p.GetOrientation()[0]) + " at " + P3(p.GetPosition());
        OZG_Session s = OZG_Sessions.SeatedIn(uid);
        if (s)
        {
            int no = s.SeatOf(uid);
            detail = detail + "; seat " + no.ToString() + " faces " + F2(s.m_R.Seats[no].Yaw);
        }
        return true;
    }

    // The deck a player holds in his hands, or the first deck in his
    // inventory; null when he has none.
    static OZG_Deck_Base DeckOf(PlayerBase p)
    {
        if (!p)
            return null;
        OZG_Deck_Base deck = OZG_Deck_Base.Cast(p.GetHumanInventory().GetEntityInHands());
        if (deck)
            return deck;
        array<EntityAI> items = new array<EntityAI>();
        p.GetInventory().EnumerateInventory(InventoryTraversalType.PREORDER, items);
        for (int i = 0; i < items.Count(); i++)
        {
            deck = OZG_Deck_Base.Cast(items[i]);
            if (deck)
                return deck;
        }
        return null;
    }

    // `deck <class> slots= cards= free= faces=<different faces> looks=<look>:<how many>,..`
    static string DeckLine(OZG_Deck_Base deck)
    {
        int held = deck.GetInventory().AttachmentCount();
        string s = "deck " + deck.GetType() + " slots=" + deck.OZG_Slots().ToString();
        s = s + " cards=" + held.ToString() + " free=" + deck.OZG_Free().ToString();
        array<string> faces = new array<string>();
        array<int> looks = new array<int>();
        array<int> counts = new array<int>();
        for (int i = 0; i < held; i++)
        {
            OZG_Card_Base card = OZG_Card_Base.Cast(deck.GetInventory().GetAttachmentFromIndex(i));
            if (!card)
                continue;
            if (faces.Find(card.OZG_Face()) < 0)
                faces.Insert(card.OZG_Face());
            int at = looks.Find(card.OZG_Look());
            if (at < 0)
            {
                looks.Insert(card.OZG_Look());
                counts.Insert(1);
            }
            else
            {
                counts[at] = counts[at] + 1;
            }
        }
        s = s + " faces=" + faces.Count().ToString() + " looks=";
        for (int k = 0; k < looks.Count(); k++)
        {
            if (k > 0)
                s = s + ",";
            s = s + looks[k].ToString() + ":" + counts[k].ToString();
        }
        return s;
    }

    // A card out of a deck for each face named, and gone; a face named twice
    // takes two cards. Returns how many were found.
    static int PullFrom(OZG_Deck_Base deck, string faces)
    {
        array<string> wanted = new array<string>();
        OZG_Cards.Parse(faces, wanted);
        int gone = 0;
        int held = deck.GetInventory().AttachmentCount();
        for (int i = 0; i < held; i++)
        {
            OZG_Card_Base card = OZG_Card_Base.Cast(deck.GetInventory().GetAttachmentFromIndex(i));
            if (!card)
                continue;
            int at = wanted.Find(card.OZG_Face());
            if (at < 0)
                continue;
            wanted.Remove(at);
            GetGame().ObjectDelete(card);
            gone++;
        }
        return gone;
    }

    // cards who=: the deck a player carries, counted.
    static bool OpCards(map<string, string> args, out string detail)
    {
        string uid;
        PlayerBase p = Who(args, uid);
        OZG_Deck_Base deck = DeckOf(p);
        if (!deck)
        {
            detail = "cards: '" + uid + "' carries no deck";
            return true;
        }
        detail = DeckLine(deck);
        return true;
    }

    // pull who= face="<face> [<face> ..]", or pull id= face=..: a card of each
    // face out of the deck a player carries, or out of a laid-out game's deck,
    // and gone.
    static bool OpPull(map<string, string> args, out string detail)
    {
        string faces = OZG_VerbOps.Arg(args, "face", "As");
        OZG_Deck_Base deck;
        if (OZG_VerbOps.Arg(args, "id", "") != "")
        {
            OZG_Session s = Sess(args, detail);
            if (!s)
                return false;
            deck = s.m_Place.OZG_Deck();
        }
        else
        {
            string uid;
            PlayerBase p = Who(args, uid);
            deck = DeckOf(p);
        }
        if (!deck)
        {
            detail = "pull: no deck there";
            return true;
        }
        detail = "pulled " + PullFrom(deck, faces).ToString() + " of '" + faces + "'; a tick later: cards or held";
        return true;
    }

    // stuff id= face=<face> [style=classic] [n=1]: cards of a face put into a
    // laid-out game: into the deck's free slots, then beside it.
    static bool OpStuff(map<string, string> args, out string detail)
    {
        OZG_Session s = Sess(args, detail);
        if (!s)
            return false;
        string face = OZG_VerbOps.Arg(args, "face", "As");
        string style = OZG_VerbOps.Arg(args, "style", "classic");
        int n = OZG_VerbOps.Arg(args, "n", "1").ToInt();
        OZG_Deck_Base deck = s.m_Place.OZG_Deck();
        int inDeck = 0;
        int beside = 0;
        for (int i = 0; i < n; i++)
        {
            OZG_Card_Base card;
            if (deck && deck.OZG_Free() > 0)
                card = OZG_Card_Base.Cast(deck.GetInventory().CreateAttachment(OZG_Const.CARD_PREFIX + face));
            if (card)
            {
                inDeck++;
            }
            else
            {
                s.m_Place.OZG_Open();
                card = OZG_Card_Base.Cast(s.m_Place.GetInventory().CreateEntityInCargo(OZG_Const.CARD_PREFIX + face));
                if (card)
                    beside++;
            }
            if (card)
                card.OZG_SetStyle(style);
        }
        detail = "stuffed " + face + ": deck=" + inDeck.ToString() + " beside=" + beside.ToString();
        return true;
    }

    // undeck who=: every deck a player carries is deleted, with its cards.
    static bool OpUndeck(map<string, string> args, out string detail)
    {
        string uid;
        PlayerBase p = Who(args, uid);
        if (!p)
        {
            detail = "undeck: nobody is '" + uid + "'";
            return false;
        }
        array<EntityAI> items = new array<EntityAI>();
        p.GetInventory().EnumerateInventory(InventoryTraversalType.PREORDER, items);
        EntityAI held = p.GetHumanInventory().GetEntityInHands();
        if (held && items.Find(held) < 0)
            items.Insert(held);
        int gone = 0;
        for (int i = 0; i < items.Count(); i++)
        {
            if (items[i] && items[i].IsInherited(OZG_Deck_Base))
            {
                GetGame().ObjectDelete(items[i]);
                gone++;
            }
        }
        detail = "undeck: " + gone.ToString() + " deck(s) of " + uid + " deleted";
        return true;
    }

    // held id=: what the place holds: its deck, and the cards beside it.
    // grip who=<me|id>: the world frames of a few bones and of the item in the
    // hands (each as its X, Y, Z axes and position), to measure where a hold
    // pose puts an item against the hand.
    static bool OpGrip(map<string, string> args, out string detail)
    {
        string uid;
        PlayerBase p = Who(args, uid);
        if (!p)
        {
            detail = "grip: nobody is '" + uid + "'";
            return false;
        }
        EntityAI held = p.GetHumanInventory().GetEntityInHands();
        string line = "grip " + uid;
        if (held)
            line = line + " item=" + held.GetType();
        line = line + GripFrame(p, "RightHand");
        line = line + GripFrame(p, "RightHand_Dummy");
        line = line + GripFrame(p, "RightForeArmRoll");
        line = line + GripFrame(p, "Spine3");
        line = line + GripFrame(p, "Head");
        if (held)
        {
            vector m[4];
            held.GetTransform(m);
            string axes = GripV(m[0]) + "," + GripV(m[1]);
            axes = axes + "," + GripV(m[2]) + "," + GripV(m[3]);
            line = line + " | ITEM " + axes;
        }
        detail = line;
        return true;
    }

    // hold who=<me|id> what=<class>: whatever is in the hands is deleted and the
    // thing named is made in them a moment later, to look at how it is held.
    // A fan does not stay: it deletes itself out of a dealt game's hands.
    static bool OpHold(map<string, string> args, out string detail)
    {
        string uid;
        PlayerBase p = Who(args, uid);
        if (!p)
        {
            detail = "hold: nobody is '" + uid + "'";
            return false;
        }
        string what = OZG_VerbOps.Arg(args, "what", "");
        if (what == "")
        {
            detail = "hold: what=<class>";
            return false;
        }
        EntityAI held = p.GetHumanInventory().GetEntityInHands();
        string was = "nothing";
        if (held)
        {
            was = held.GetType();
            GetGame().ObjectDelete(held);
        }
        GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(OZG_WorldOps.HoldMake, 400, false, p, what);
        detail = "hold " + uid + ": " + was + " gone, " + what + " coming";
        return true;
    }

    // fan who= n= [deck=class]: a fan of n cards in a player's hands, made when
    // they hold nothing, to look at how it spreads. A seated player's game sets
    // his fan back at its next tick.
    static bool OpFan(map<string, string> args, out string detail)
    {
        string uid;
        PlayerBase p = Who(args, uid);
        if (!p)
        {
            detail = "fan: nobody is '" + uid + "'";
            return false;
        }
        int n = OZG_VerbOps.Arg(args, "n", "8").ToInt();
        string deck = OZG_VerbOps.Arg(args, "deck", "OZG_Deck_Classic");
        EntityAI held = p.GetHumanInventory().GetEntityInHands();
        OZG_Hand fan = OZG_Hand.Cast(held);
        if (!fan && !held)
            fan = OZG_Hand.Cast(p.GetHumanInventory().CreateInHands("OZG_Hand"));
        if (!fan)
        {
            detail = "fan: the hands hold something else";
            return false;
        }
        fan.OZG_Set(n, OZG_Decks.NumberOf(deck));
        string nText = n.ToString();
        detail = "fan of " + nText + " cards in the hands of " + uid;
        return true;
    }

    // world [id=]: what a place shows of its game (game in the world design §5):
    // the kind of its line and what the line holds, read back.
    static bool OpWorld(map<string, string> args, out string detail)
    {
        OZG_Session s = Sess(args, detail);
        if (!s || !s.m_Place)
            return false;
        array<int> words = new array<int>();
        s.m_Place.OZG_WorldWords(words);
        int kind = s.m_Place.OZG_WorldKind();
        vector o = s.m_Place.GetOrientation();
        float yawF = o[0];
        int yaw = Math.Round(yawF);
        string yawText = yaw.ToString();
        string line = OZG_WorldLine.Describe(kind, words);
        detail = "world " + s.Id() + " yaw=" + yawText + ": " + line;
        return true;
    }

    // axes [id=]: how a place lies, as the server has it: its orientation, its
    // direction and aside, its transform's X and Z, and every taken seat in the
    // place's own frame (x right, z forward). The measure of the board's turn.
    static bool OpAxes(map<string, string> args, out string detail)
    {
        OZG_Session s = Sess(args, detail);
        if (!s || !s.m_Place)
            return false;
        OZG_Place place = s.m_Place;
        vector m4[4];
        place.GetTransform(m4);
        vector o = place.GetOrientation();
        vector d = place.GetDirection();
        vector a = place.GetDirectionAside();
        string text = "axes " + s.Id() + ": ori " + AxisText(o);
        text = text + " dir " + AxisText(d);
        text = text + " aside " + AxisText(a);
        text = text + " X " + AxisText(m4[0]);
        text = text + " Z " + AxisText(m4[2]);
        for (int i = 0; i < s.m_R.Seats.Count(); i++)
        {
            OZG_SeatRec r = s.m_R.Seats[i];
            if (r.Uid == "")
                continue;
            vector rel = place.WorldToModel(r.Where());
            string no = i.ToString();
            text = text + " | seat" + no + " " + AxisText(rel);
        }
        detail = text;
        return true;
    }

    protected static string AxisText(vector v)
    {
        float x = Math.Round(v[0] * 100.0) / 100.0;
        float y = Math.Round(v[1] * 100.0) / 100.0;
        float z = Math.Round(v[2] * 100.0) / 100.0;
        string xs = x.ToString();
        string ys = y.ToString();
        string zs = z.ToString();
        return "(" + xs + " " + ys + " " + zs + ")";
    }

    // fanof who=: what the fan in a player's hands carries (OZG_Hand.OZG_Describe).
    static bool OpFanOf(map<string, string> args, out string detail)
    {
        string uid;
        PlayerBase p = Who(args, uid);
        if (!p)
        {
            detail = "fanof: nobody is '" + uid + "'";
            return false;
        }
        OZG_Hand fan = OZG_Hand.Cast(p.GetHumanInventory().GetEntityInHands());
        if (!fan)
        {
            detail = "fanof: no fan in the hands of " + uid;
            return false;
        }
        detail = "fan of " + uid + ": " + fan.OZG_Describe();
        return true;
    }

    static void HoldMake(PlayerBase p, string what)
    {
        if (!p)
            return;
        EntityAI made = p.GetHumanInventory().CreateInHands(what);
        if (made)
            OZG_Log.Info("stand: hold " + what + " made in the hands");
        else
            OZG_Log.Warn("stand: hold " + what + " not made in the hands");
    }

    protected static string GripFrame(PlayerBase p, string bone)
    {
        int index = p.GetBoneIndexByName(bone);
        if (index == -1)        // the number of a bone may well be below zero
            return " | " + bone + " none";
        vector m[4];
        p.GetBoneTransformWS(index, m);
        string axes = GripV(m[0]) + "," + GripV(m[1]);
        axes = axes + "," + GripV(m[2]) + "," + GripV(m[3]);
        return " | " + bone + " " + axes;
    }

    protected static string GripV(vector v)
    {
        float x = Math.Round(v[0] * 10000.0) / 10000.0;
        float y = Math.Round(v[1] * 10000.0) / 10000.0;
        float z = Math.Round(v[2] * 10000.0) / 10000.0;
        return x.ToString() + " " + y.ToString() + " " + z.ToString();
    }

    static bool OpHeld(map<string, string> args, out string detail)
    {
        OZG_Session s = Sess(args, detail);
        if (!s)
            return false;
        int beside = 0;
        CargoBase cargo = s.m_Place.GetInventory().GetCargo();
        if (cargo)
            beside = cargo.GetItemCount();
        OZG_Deck_Base deck = s.m_Place.OZG_Deck();
        if (!deck)
        {
            detail = "held: no deck; beside=" + beside.ToString();
            return true;
        }
        detail = "held: " + DeckLine(deck) + " beside=" + beside.ToString();
        return true;
    }

    // loose at="x y z" [r=2] [sweep=1]: the cards that lie on the ground near
    // a point, each as face/look; with sweep they are deleted.
    static bool OpLoose(map<string, string> args, out string detail)
    {
        vector at = At(args, "at");
        float r = OZG_VerbOps.Arg(args, "r", "2").ToFloat();
        bool sweep = OZG_VerbOps.Arg(args, "sweep", "0") == "1";
        array<Object> found = new array<Object>();
        GetGame().GetObjectsAtPosition(at, r, found, null);
        int n = 0;
        string faces = "";
        for (int i = 0; i < found.Count(); i++)
        {
            OZG_Card_Base card = OZG_Card_Base.Cast(found[i]);
            if (!card || card.GetHierarchyParent())
                continue;
            n++;
            faces = faces + " " + card.OZG_Face() + "/" + card.OZG_Look().ToString();
            if (sweep)
                GetGame().ObjectDelete(card);
        }
        detail = "loose: " + n.ToString() + faces;
        return true;
    }

    // give who= [what=class | deck=class]: a thing into a player's hands,
    // else into the inventory.
    static bool OpGive(map<string, string> args, out string detail)
    {
        string uid;
        PlayerBase p = Who(args, uid);
        if (!p)
        {
            detail = "give: nobody is '" + uid + "'";
            return false;
        }
        string deck = OZG_VerbOps.Arg(args, "what", "");
        if (deck == "")
            deck = OZG_VerbOps.Arg(args, "deck", "OZG_Deck_Classic");
        // A card goes into the pockets unless hands=1; style= its look.
        bool cardThing = deck.IndexOf(OZG_Const.CARD_PREFIX) == 0;
        bool toHands = !cardThing || OZG_VerbOps.Arg(args, "hands", "0") == "1";
        EntityAI made;
        if (toHands)
            made = p.GetHumanInventory().CreateInHands(deck);
        if (!made)
            made = p.GetInventory().CreateInInventory(deck);
        if (!made && cardThing)
            made = p.GetHumanInventory().CreateInHands(deck);
        OZG_Card_Base madeCard = OZG_Card_Base.Cast(made);
        string style = OZG_VerbOps.Arg(args, "style", "");
        if (madeCard && style != "")
            madeCard.OZG_SetStyle(style);
        bool given = made != null;
        detail = "give " + deck + " to " + uid + ": " + B(given);
        if (made)
        {
            string where = "inventory";
            if (made == p.GetHumanInventory().GetEntityInHands())
                where = "hands";
            detail = detail + " (" + where + ")";
        }
        return true;
    }

    // ---------------------------------------------------------------- sleights

    // The first card of a face a player carries (OZG_DeckRead.PocketCards);
    // null for none.
    protected static OZG_Card_Base PocketOf(PlayerBase p, string face)
    {
        array<OZG_Card_Base> cards = new array<OZG_Card_Base>();
        OZG_DeckRead.PocketCards(p, cards);
        for (int i = 0; i < cards.Count(); i++)
        {
            if (cards[i].OZG_Face() == face)
                return cards[i];
        }
        return null;
    }

    // pockets [who=me|<id>]: the cards a player carries, outside any deck,
    // each as face/look/sign and where (h: in the hands, p: in the pockets),
    // with how many there are.
    static bool OpPockets(map<string, string> args, out string detail)
    {
        string uid;
        PlayerBase p = Who(args, uid);
        if (!p)
        {
            detail = "pockets: nobody is '" + uid + "'";
            return false;
        }
        array<OZG_Card_Base> cards = new array<OZG_Card_Base>();
        OZG_DeckRead.PocketCards(p, cards);
        EntityAI hands = p.GetHumanInventory().GetEntityInHands();
        detail = "pockets of " + uid + ": " + cards.Count().ToString();
        for (int i = 0; i < cards.Count(); i++)
        {
            OZG_Card_Base c = cards[i];
            string where = "p";
            if (c == hands)
                where = "h";
            string one = " " + c.OZG_Face() + "/" + c.OZG_Look().ToString() + "/" + c.OZG_Sign().ToString();
            detail = detail + one + "/" + where;
        }
        return true;
    }

    // sleight id=<place> [who=me|<id>] kind=slip|swap|throw [face=<face>]
    // [card=<name>] [more=1] [after=<ms>]: a sleight asked for as a window
    // asks it (card sharp's design §9): slip the card of `face` the player
    // carries into his hand; swap it for the card `card` of his hand; throw
    // the card `card` to the discards (more=1: the second card of the same
    // throw). The answer is the session's: ok, or the refusal.
    static bool OpSleight(map<string, string> args, out string detail)
    {
        OZG_Session s = Sess(args, detail);
        if (!s)
            return false;
        string uid;
        PlayerBase p = Who(args, uid);
        if (!p)
        {
            detail = "sleight: nobody is '" + uid + "'";
            return false;
        }
        string kind = OZG_VerbOps.Arg(args, "kind", "slip");
        string face = OZG_VerbOps.Arg(args, "face", "");
        OZG_WAsk ask = new OZG_WAsk();
        ask.PlaceId = s.Id();
        ask.Move = OZG_VerbOps.Arg(args, "card", "");
        if (OZG_VerbOps.Arg(args, "more", "0") == "1")
            ask.How = OZG_Const.HOW_MORE;
        if (face != "")
        {
            OZG_Card_Base card = PocketOf(p, face);
            if (!card)
            {
                detail = "sleight: " + uid + " carries no " + face;
                return true;
            }
            ask.CardKey = OZG_Keys.Of(card);
        }
        string op = OZG_Const.OP_SLIP;
        if (kind == "swap")
            op = OZG_Const.OP_SWAP;
        else if (kind == "throw")
            op = OZG_Const.OP_THROW;
        int after = OZG_VerbOps.Arg(args, "after", "0").ToInt();
        if (after > 0)
        {
            GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(SleightLater, after, false, s.Id(), uid, op, ask.Move, ask.How, ask.CardKey);
            detail = "sleight " + op + " by " + uid + " in " + after.ToString() + " ms";
            return true;
        }
        string why = s.Ask(p, op, ask);
        if (why != "")
        {
            detail = "sleight " + op + " refused " + why;
            return true;
        }
        detail = "sleight " + op + " ok; used " + s.SleightsOf(uid).ToString() + "; " + s.Describe();
        return true;
    }

    static void SleightLater(string placeId, string uid, string op, string move, string how, string key)
    {
        OZG_Session s = OZG_Sessions.ById(placeId);
        PlayerBase p = OZG_Sessions.PlayerOf(uid);
        if (!s || !p)
            return;
        OZG_WAsk ask = new OZG_WAsk();
        ask.PlaceId = placeId;
        ask.Move = move;
        ask.How = how;
        ask.CardKey = key;
        string why = s.Ask(p, op, ask);
        if (why == "")
            why = "ok";
        OZG_Log.Info("stand: a later sleight " + op + " by " + uid + ": " + why);
    }

    // The key of the first card of a face in a laid-out game that `uid`
    // reads and that `taken` does not hold yet; "" for none.
    protected static string ReadKey(OZG_Session s, string uid, string face, array<string> taken)
    {
        array<EntityAI> things = new array<EntityAI>();
        OZG_DeckRead.ThingsOf(s.m_Place, things);
        for (int i = 0; i < things.Count(); i++)
        {
            OZG_Card_Base card = OZG_Card_Base.Cast(things[i]);
            if (!card || card.OZG_Face() != face || !card.OZG_Reads(uid))
                continue;
            string key = OZG_Keys.Of(card);
            if (taken.Find(key) >= 0)
                continue;
            return key;
        }
        return "";
    }

    // stack id=<place> [who=me|dealer|<id>] [in=<faces>] [out=<n>|<faces>]
    // [picks=<faces>] [after=<ms>]: the dealer deals with his three (card
    // sharp's design §6.5), as the window sends them with "Deal": the cards
    // of those faces he carries put into the deck, n cards out of it by
    // chance or the cards of those faces he reads, the cards of those faces
    // he reads dealt to him first. Faces are parted by spaces. Only the
    // dealer by the rules may deal (since 2026-11-30).
    static bool OpStack(map<string, string> args, out string detail)
    {
        OZG_Session s = Sess(args, detail);
        if (!s)
            return false;
        string uid;
        PlayerBase p = WhoAt(s, args, uid);
        if (!p)
        {
            detail = "stack: nobody is '" + uid + "'";
            return false;
        }
        array<string> taken = new array<string>();
        array<string> faces = new array<string>();
        string inList = "";
        int i;
        OZG_Cards.Parse(OZG_VerbOps.Arg(args, "in", ""), faces);
        for (i = 0; i < faces.Count(); i++)
        {
            OZG_Card_Base pocket = PocketOf(p, faces[i]);
            if (!pocket)
            {
                detail = "stack: " + uid + " carries no " + faces[i];
                return true;
            }
            string pocketKey = OZG_Keys.Of(pocket);
            if (inList != "")
                inList = inList + ",";
            inList = inList + pocketKey;
        }
        string outList = "";
        string outArg = OZG_VerbOps.Arg(args, "out", "");
        int byChance = outArg.ToInt();
        if (byChance > 0 && byChance.ToString() == outArg)
        {
            for (i = 0; i < byChance; i++)
            {
                if (outList != "")
                    outList = outList + ",";
                outList = outList + OZG_Const.ANY_CARD;
            }
        }
        else
        {
            faces.Clear();
            OZG_Cards.Parse(outArg, faces);
            for (i = 0; i < faces.Count(); i++)
            {
                string outKey = ReadKey(s, uid, faces[i], taken);
                if (outKey == "")
                {
                    detail = "stack: " + uid + " reads no " + faces[i] + " there";
                    return true;
                }
                taken.Insert(outKey);
                if (outList != "")
                    outList = outList + ",";
                outList = outList + outKey;
            }
        }
        string pickList = "";
        faces.Clear();
        OZG_Cards.Parse(OZG_VerbOps.Arg(args, "picks", ""), faces);
        for (i = 0; i < faces.Count(); i++)
        {
            string pickKey = ReadKey(s, uid, faces[i], taken);
            if (pickKey == "")
            {
                detail = "stack: " + uid + " reads no " + faces[i] + " there";
                return true;
            }
            taken.Insert(pickKey);
            if (pickList != "")
                pickList = pickList + ",";
            pickList = pickList + pickKey;
        }
        string stack = "in=" + inList + ";out=" + outList + ";pick=" + pickList;
        int after = OZG_VerbOps.Arg(args, "after", "0").ToInt();
        if (after > 0)
        {
            GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(AskLater, after, false, s.Id(), uid, OZG_Const.OP_DEAL, "", "", stack);
            detail = "deal with a stack by " + uid + " in " + after.ToString() + " ms";
            return true;
        }
        OZG_WAsk ask = new OZG_WAsk();
        ask.PlaceId = s.Id();
        ask.Stack = stack;
        string why = s.Ask(p, OZG_Const.OP_DEAL, ask);
        if (why != "")
        {
            detail = "stack refused " + why;
            return true;
        }
        detail = "dealt with a stack; used " + s.SleightsOf(uid).ToString() + "; " + s.Describe();
        return true;
    }

    // deckreads id=<place> [who=me|<id>]: the cards of the deck the head of
    // that player's view names for him to choose or take out (design §6.5),
    // each as face/look/sign, with how many sleights the head says he did
    // and may, and how many cards he may choose.
    static bool OpDeckReads(map<string, string> args, out string detail)
    {
        OZG_Session s = Sess(args, detail);
        if (!s)
            return false;
        string uid;
        Who(args, uid);
        string head = s.HeadFor(uid);
        OZG_WView v;
        string err;
        if (!JsonFileLoader<OZG_WView>.LoadData(head, v, err) || !v)
        {
            detail = "deckreads: the head did not read: " + err;
            return true;
        }
        int n = 0;
        if (v.DeckReads)
            n = v.DeckReads.Count();
        detail = "head of " + uid + ": sleights " + v.SleightsUsed.ToString() + " of " + v.SleightsMost.ToString();
        detail = detail + " picks " + v.PicksMost.ToString() + " deckreads " + n.ToString() + ":";
        for (int i = 0; i < n; i++)
        {
            OZG_WDeckCard c = v.DeckReads[i];
            detail = detail + " " + c.Face + "/" + c.Look.ToString() + "/" + c.Sign.ToString();
        }
        // The cards drawn out by chance for him (OP_DECK_DRAW), with their keys
        // for a stack's out=.
        int drawn = 0;
        if (v.Drawn)
            drawn = v.Drawn.Count();
        detail = detail + "; drawn " + drawn.ToString() + ":";
        for (int k = 0; k < drawn; k++)
        {
            OZG_WDeckCard d = v.Drawn[k];
            detail = detail + " " + d.Key + "=" + d.Face;
        }
        detail = detail + "; kinds " + v.SleightKinds;
        // Who deals the next deal by the rules (-1 while one is played).
        string dealerSeat = v.DealerSeat.ToString();
        detail = detail + "; dealer seat " + dealerSeat;
        return true;
    }

    // sleights id=<place>: the deal's number and every player's sleights in
    // it.
    static bool OpSleights(map<string, string> args, out string detail)
    {
        OZG_Session s = Sess(args, detail);
        if (!s)
            return false;
        detail = "deal " + s.m_R.DealNo.ToString() + " sleights:";
        if (s.m_R.SleightUids.Count() == 0)
            detail = detail + " none";
        for (int i = 0; i < s.m_R.SleightUids.Count(); i++)
            detail = detail + " " + s.m_R.SleightUids[i] + "=" + s.SleightsOf(s.m_R.SleightUids[i]).ToString();
        return true;
    }

    // The cards `mark` and `markof` look at: in=me those the first player
    // carries, at any depth; otherwise those of the laid-out game id=.
    protected static bool CardsIn(map<string, string> args, array<EntityAI> into, out string detail)
    {
        into.Clear();
        if (OZG_VerbOps.Arg(args, "in", "place") == "me")
        {
            PlayerBase me = FirstPlayer();
            if (!me)
            {
                detail = "nobody is connected";
                return false;
            }
            me.GetInventory().EnumerateInventory(InventoryTraversalType.PREORDER, into);
            return true;
        }
        OZG_Session s = Sess(args, detail);
        if (!s)
            return false;
        OZG_DeckRead.ThingsOf(s.m_Place, into);
        return true;
    }

    // mark [id=<place> | in=me] face=<face>|all [who=me|<id>] [n=1] [sign=0]:
    // n cards of that face (all: every card) marked by `who`, as the marking
    // tool would; sign 0 draws a sign by chance. Only for the stand: a player
    // cannot mark a card that lies in a place (design §4.2).
    static bool OpMark(map<string, string> args, out string detail)
    {
        array<EntityAI> things = new array<EntityAI>();
        if (!CardsIn(args, things, detail))
            return false;
        string uid;
        Who(args, uid);
        if (uid == "")
        {
            detail = "mark: nobody to mark it";
            return true;
        }
        string face = OZG_VerbOps.Arg(args, "face", "As");
        int n = OZG_VerbOps.Arg(args, "n", "1").ToInt();
        if (face == "all")
            n = things.Count();
        int sign = OZG_VerbOps.Arg(args, "sign", "0").ToInt();
        OZG_Random dice = new OZG_Random();
        int done = 0;
        for (int i = 0; i < things.Count() && done < n; i++)
        {
            OZG_Card_Base card = OZG_Card_Base.Cast(things[i]);
            if (!card)
                continue;
            if (face != "all" && card.OZG_Face() != face)
                continue;
            int drawn = sign;
            if (drawn <= 0)
                drawn = 1 + dice.Below(99);
            card.OZG_MarkBy(uid, drawn);
            done++;
        }
        detail = "marked " + done.ToString() + " of " + face;
        return true;
    }

    // markof [id=<place> | in=me] face=<face>|all [who=me|<id>] [only=notices]:
    // each card of that face (all: each marked card) as its face, its sign,
    // whether `who` marked it, reads it and notices it, and how many notice
    // it. only=notices keeps the cards `who` notices, and counts them first.
    static bool OpMarkOf(map<string, string> args, out string detail)
    {
        array<EntityAI> things = new array<EntityAI>();
        if (!CardsIn(args, things, detail))
            return false;
        string uid;
        Who(args, uid);
        string face = OZG_VerbOps.Arg(args, "face", "As");
        bool onlyNoticed = OZG_VerbOps.Arg(args, "only", "") == "notices";
        string list = "";
        int noticed = 0;
        for (int i = 0; i < things.Count(); i++)
        {
            OZG_Card_Base card = OZG_Card_Base.Cast(things[i]);
            if (!card)
                continue;
            if (face == "all" && !card.OZG_Marked())
                continue;
            if (face != "all" && card.OZG_Face() != face)
                continue;
            if (onlyNoticed && !card.OZG_Notices(uid))
                continue;
            if (card.OZG_Notices(uid))
                noticed++;
            string one = " " + card.OZG_Face() + " sign=" + card.OZG_Sign().ToString();
            one = one + " by_who=" + B(card.OZG_MarkedBy() == uid);
            one = one + " reads=" + B(card.OZG_Reads(uid));
            one = one + " notices=" + B(card.OZG_Notices(uid));
            one = one + " noticers=" + card.OZG_NoticerCount().ToString();
            list = list + one + ";";
        }
        detail = face + ":";
        if (onlyNoticed)
            detail = detail + " " + noticed.ToString() + " noticed:";
        detail = detail + list;
        return true;
    }

    // reads id=<place> seat=<n>: what the view of that seat's player carries
    // as reads: a back as "<seat>:<face>/<sign>", -1 for the top of the stock;
    // a face as "f<card>/<sign>".
    static bool OpReads(map<string, string> args, out string detail)
    {
        OZG_Session s = Sess(args, detail);
        if (!s)
            return false;
        int seat = OZG_VerbOps.Arg(args, "seat", "0").ToInt();
        if (seat < 0 || seat >= s.m_R.Seats.Count() || !s.m_Game)
        {
            detail = "reads: no seat " + seat.ToString() + " in a game";
            return true;
        }
        array<ref OZG_WRead> reads = new array<ref OZG_WRead>();
        s.m_Game.ReadsFor(seat, s.m_R.Seats[seat].Uid, reads);
        detail = "reads seat " + seat.ToString() + ":";
        if (reads.Count() == 0)
            detail = detail + " none";
        for (int i = 0; i < reads.Count(); i++)
        {
            OZG_WRead r = reads[i];
            string one = " " + r.Seat.ToString() + ":" + r.Face;
            if (r.CardName != "")
                one = " f" + r.CardName;
            detail = detail + one + "/" + r.Sign.ToString();
        }
        return true;
    }

    // craft what=mark|study [face=As] [in=me | in=place id=<place>]: the
    // server's half of a finished gesture. mark: as the game's crafting action
    // ends one (PerformRecipeServer), the thing in the first player's hands on
    // the first card of that face the player carries (in=place: in the
    // laid-out game's deck, which the recipe must refuse); the recipe's own
    // check comes first, so a refusal is an answer and no script error.
    // study: the end of "Study closely" (OZG_Study.Done) on that card.
    static bool OpCraft(map<string, string> args, out string detail)
    {
        PlayerBase me = FirstPlayer();
        if (!me)
        {
            detail = "craft: nobody is connected";
            return false;
        }
        string uid = OZG_Who.Uid(me);
        string what = OZG_VerbOps.Arg(args, "what", "mark");
        RecipeBase recipe = OZG_Recipes.MarkRecipe();
        string recipeName = "OZG_RecipeMark";
        if (OZG_VerbOps.Arg(args, "in", "") == "")
            args.Set("in", "me");
        array<EntityAI> things = new array<EntityAI>();
        if (!CardsIn(args, things, detail))
            return false;
        string face = OZG_VerbOps.Arg(args, "face", "As");
        OZG_Card_Base card = null;
        for (int i = 0; i < things.Count() && !card; i++)
        {
            OZG_Card_Base one = OZG_Card_Base.Cast(things[i]);
            if (one && one.OZG_Face() == face)
                card = one;
        }
        if (what == "study")
        {
            if (!card)
            {
                detail = "craft study: no " + face + " carried";
                return true;
            }
            if (OZG_Cfg.Get().Cheating != 1)
            {
                detail = "craft study: refused, Cheating 0";
                return true;
            }
            OZG_Study.Done(me, card);
            detail = "craft study " + face + ": sign " + card.OZG_Sign().ToString() + " reads=" + B(card.OZG_Reads(uid));
            return true;
        }
        ItemBase hands = me.GetItemInHands();
        if (!recipe || !hands || !card)
        {
            detail = "craft " + what + ": hands=" + B(hands != null) + " card=" + B(card != null);
            return true;
        }
        // The thing in the hands must be this recipe's tool: the recipe's own
        // check does not ask what the two things are.
        if (!recipe.CheckIngredientMatch(hands, card) || !recipe.CheckRecipe(hands, card, me))
        {
            // Which check said no: the recipe's, one at a time.
            ItemBase both[2];
            both[0] = hands;
            both[1] = card;
            bool match = recipe.CheckIngredientMatch(hands, card);
            bool can = recipe.CanDo(both, me);
            bool fits = recipe.CheckConditions(both);
            detail = "craft " + what + ": refused (hands " + hands.GetType();
            detail = detail + " q=" + F2(hands.GetQuantity()) + " hl=" + hands.GetHealthLevel().ToString();
            detail = detail + " match=" + B(match) + " cando=" + B(can) + " cond=" + B(fits);
            detail = detail + " tool=" + B(OZG_Recipes.Carried(hands, me)) + " card=" + B(OZG_Recipes.Carried(card, me));
            EntityAI up = card.GetHierarchyParent();
            string parentType = "none";
            if (up)
                parentType = up.GetType();
            Man root = card.GetHierarchyRootPlayer();
            detail = detail + " in=" + parentType + " root=" + B(root != null);
            detail = detail + " att=" + card.GetInventory().AttachmentCount().ToString() + ")";
            return true;
        }
        PluginRecipesManager plugin;
        Class.CastTo(plugin, GetPlugin(PluginRecipesManager));
        int id = PluginRecipesManager.RecipeIDFromClassname(recipeName);
        plugin.PerformRecipeServer(id, hands, card, me);
        detail = "craft " + what + " on " + card.OZG_Face() + ": sign=" + card.OZG_Sign().ToString();
        detail = detail + " reads=" + B(card.OZG_Reads(uid));
        if (hands.HasQuantity())
            detail = detail + " left=" + F2(hands.GetQuantity());
        return true;
    }

    // noticecfg [grace=] [step=] [max=]: the settings of noticing (design
    // §7) set on the running server, through the settings' own bounds, for a
    // check: the file is not written, and a restart reads it again. Answers
    // the three as they stand and how many the bounds put right.
    static bool OpNoticeCfg(map<string, string> args, out string detail)
    {
        OZG_Settings cfg = OZG_Cfg.Get();
        string grace = OZG_VerbOps.Arg(args, "grace", "");
        string rise = OZG_VerbOps.Arg(args, "step", "");
        string most = OZG_VerbOps.Arg(args, "max", "");
        if (grace != "")
            cfg.NoticeGrace = grace.ToInt();
        if (rise != "")
            cfg.NoticeStep = rise.ToInt();
        if (most != "")
            cfg.NoticeMax = most.ToInt();
        // loaded= the percent a loaded face shown is noticed at, a step;
        // swaps= and swapshow= the swaps of a die and the percent one shows.
        string loaded = OZG_VerbOps.Arg(args, "loaded", "");
        if (loaded != "")
            cfg.NoticeLoaded = loaded.ToInt();
        string swaps = OZG_VerbOps.Arg(args, "swaps", "");
        if (swaps != "")
            cfg.DiceSwaps = swaps.ToInt();
        string swapShow = OZG_VerbOps.Arg(args, "swapshow", "");
        if (swapShow != "")
            cfg.ChanceDiceSwap = swapShow.ToInt();
        int putRight;
        cfg.Validate(putRight);
        detail = "notice grace=" + cfg.NoticeGrace.ToString() + " step=" + cfg.NoticeStep.ToString();
        detail = detail + " max=" + cfg.NoticeMax.ToString() + " loaded=" + cfg.NoticeLoaded.ToString();
        detail = detail + " swaps=" + cfg.DiceSwaps.ToString() + " swapshow=" + cfg.ChanceDiceSwap.ToString();
        detail = detail + " putright=" + putRight.ToString();
        return true;
    }

    // sleightcfg [per=] [slip=] [swap=] [throw=] [deckin=] [deckout=] [pick=]
    // posecfg add=<id> [label=<key or words>] [kind=0|1] [stance=erect|crouch]
    //         [gesture=<n>] | drop=<id>: the settings saved with a pose more or
    // less, as the admin's window saves them (OZG_SettingsApplier: written,
    // loaded, and sent to everyone online) -- for the stakes record's §5: a
    // pose added had not been looked for in a player's pose switch. Answers
    // the poses as they stand.
    static bool OpPoseCfg(map<string, string> args, out string detail)
    {
        string json;
        string err;
        JsonFileLoader<OZG_Settings>.MakeData(OZG_Cfg.Get(), json, err, false);
        OZG_Settings edited = new OZG_Settings();
        if (!JsonFileLoader<OZG_Settings>.LoadData(json, edited, err))
        {
            detail = "posecfg: the settings did not copy: " + err;
            return false;
        }
        string add = OZG_VerbOps.Arg(args, "add", "");
        string drop = OZG_VerbOps.Arg(args, "drop", "");
        if (add != "")
        {
            string label = OZG_VerbOps.Arg(args, "label", add);
            int kind = OZG_VerbOps.Arg(args, "kind", "0").ToInt();
            string stance = OZG_VerbOps.Arg(args, "stance", "erect");
            int gesture = OZG_VerbOps.Arg(args, "gesture", "0").ToInt();
            edited.PoseList.Insert(OZG_Pose.Make(add, label, kind, stance, gesture));
        }
        if (drop != "")
        {
            for (int i = edited.PoseList.Count() - 1; i >= 0; i--)
            {
                if (edited.PoseList[i] && edited.PoseList[i].PoseId == drop)
                    edited.PoseList.RemoveOrdered(i);
            }
        }
        JsonFileLoader<OZG_Settings>.MakeData(edited, json, err, false);
        OZG_SettingsApplier applier = new OZG_SettingsApplier();
        bool saved = applier.Apply(json);
        string ids = "";
        array<ref OZG_Pose> poses = OZG_Cfg.Get().PoseList;
        for (int p = 0; p < poses.Count(); p++)
        {
            if (p > 0)
                ids = ids + ",";
            ids = ids + poses[p].PoseId;
        }
        string savedText = "0";
        if (saved)
            savedText = "1";
        detail = "posecfg saved=" + savedText + " poses=" + ids;
        return saved;
    }

    // [spot=] [picks=] [all=] [board=]: the sleights' settings (card sharp's
    // design §7) set on the running server, through the settings' own bounds,
    // for a check; all= sets the seven chances at once, board= the minutes
    // between a player's sleights on a board (0: no wait). The file is not
    // written, and a restart reads it again. Answers them as they stand and
    // how many the bounds put right.
    static bool OpSleightCfg(map<string, string> args, out string detail)
    {
        OZG_Settings cfg = OZG_Cfg.Get();
        string all = OZG_VerbOps.Arg(args, "all", "");
        if (all != "")
        {
            int every = all.ToInt();
            cfg.CaughtSlip = every;
            cfg.CaughtReplace = every;
            cfg.CaughtThrow = every;
            cfg.CaughtDeckIn = every;
            cfg.CaughtDeckOut = every;
            cfg.CaughtPick = every;
            cfg.SpotPercent = every;
        }
        string v = OZG_VerbOps.Arg(args, "per", "");
        if (v != "")
            cfg.SleightsPerDeal = v.ToInt();
        v = OZG_VerbOps.Arg(args, "slip", "");
        if (v != "")
            cfg.CaughtSlip = v.ToInt();
        v = OZG_VerbOps.Arg(args, "swap", "");
        if (v != "")
            cfg.CaughtReplace = v.ToInt();
        v = OZG_VerbOps.Arg(args, "throw", "");
        if (v != "")
            cfg.CaughtThrow = v.ToInt();
        v = OZG_VerbOps.Arg(args, "deckin", "");
        if (v != "")
            cfg.CaughtDeckIn = v.ToInt();
        v = OZG_VerbOps.Arg(args, "deckout", "");
        if (v != "")
            cfg.CaughtDeckOut = v.ToInt();
        v = OZG_VerbOps.Arg(args, "pick", "");
        if (v != "")
            cfg.CaughtPick = v.ToInt();
        v = OZG_VerbOps.Arg(args, "spot", "");
        if (v != "")
            cfg.SpotPercent = v.ToInt();
        v = OZG_VerbOps.Arg(args, "picks", "");
        if (v != "")
            cfg.DealerPicks = v.ToInt();
        v = OZG_VerbOps.Arg(args, "board", "");
        if (v != "")
            cfg.BoardSleightMinutes = v.ToInt();
        int putRight;
        cfg.Validate(putRight);
        detail = "sleights per=" + cfg.SleightsPerDeal.ToString() + " slip=" + cfg.CaughtSlip.ToString();
        detail = detail + " swap=" + cfg.CaughtReplace.ToString() + " throw=" + cfg.CaughtThrow.ToString();
        detail = detail + " deckin=" + cfg.CaughtDeckIn.ToString() + " deckout=" + cfg.CaughtDeckOut.ToString();
        detail = detail + " pick=" + cfg.CaughtPick.ToString() + " spot=" + cfg.SpotPercent.ToString();
        detail = detail + " picks=" + cfg.DealerPicks.ToString() + " cheating=" + cfg.Cheating.ToString();
        detail = detail + " board=" + cfg.BoardSleightMinutes.ToString() + " putright=" + putRight.ToString();
        return true;
    }

    // noticer [id=<place> | in=me] face=<face>|all [who=me|<id>] [many=0]:
    // `who` made a noticer of each marked card of that face (all: of every
    // marked card), as a won roll would (design §5); with many=k the ids
    // <who>1 .. <who>k are made noticers in turn. Only for the stand.
    static bool OpNoticer(map<string, string> args, out string detail)
    {
        array<EntityAI> things = new array<EntityAI>();
        if (!CardsIn(args, things, detail))
            return false;
        string uid;
        Who(args, uid);
        if (uid == "")
        {
            detail = "noticer: nobody to notice it";
            return true;
        }
        string face = OZG_VerbOps.Arg(args, "face", "As");
        int many = OZG_VerbOps.Arg(args, "many", "0").ToInt();
        array<string> ids = new array<string>();
        if (many <= 0)
            ids.Insert(uid);
        for (int m = 1; m <= many; m++)
            ids.Insert(uid + m.ToString());
        int done = 0;
        for (int i = 0; i < things.Count(); i++)
        {
            OZG_Card_Base card = OZG_Card_Base.Cast(things[i]);
            if (!card || !card.OZG_Marked())
                continue;
            if (face != "all" && card.OZG_Face() != face)
                continue;
            for (int k = 0; k < ids.Count(); k++)
                card.OZG_AddNoticer(ids[k]);
            done++;
        }
        detail = "noticer: " + ids.Count().ToString() + " id(s)";
        detail = detail + " on " + done.ToString() + " card(s) of " + face;
        return true;
    }

    // whole id=<place>: every hidden card of the game in play, in one line:
    // each hand as <seat>[cards], the table, the stock from the card drawn
    // next to the trump at its end (the game's Everything; never sent to a
    // client).
    static bool OpWhole(map<string, string> args, out string detail)
    {
        OZG_Session s = Sess(args, detail);
        if (!s)
            return false;
        if (!s.m_Game)
        {
            detail = "whole: no game";
            return true;
        }
        detail = s.m_Game.Everything();
        return true;
    }

    // How many cards of a place the id `uid` notices.
    protected static int NoticedIn(OZG_Place place, string uid)
    {
        array<EntityAI> things = new array<EntityAI>();
        OZG_DeckRead.ThingsOf(place, things);
        int n = 0;
        for (int i = 0; i < things.Count(); i++)
        {
            OZG_Card_Base card = OZG_Card_Base.Cast(things[i]);
            if (card && card.OZG_Notices(uid))
                n++;
        }
        return n;
    }

    // The body of the player who deals the next deal by the game's rules (the
    // owner's word, 2026-11-30); the host's where the game names none.
    protected static PlayerBase DealerBody(OZG_Session s)
    {
        int dealer = s.NextDealer();
        if (dealer >= 0 && dealer < s.m_R.Seats.Count())
            return OZG_Sessions.PlayerOf(s.m_R.Seats[dealer].Uid);
        return OZG_Sessions.PlayerOf(s.m_R.HostUid);
    }

    // redeal id=<place> [n=10]: n deals in a row, as fast as the server runs
    // them. The game in play is ended where it stands (the stand's shortcut:
    // no move is played, nothing is said) and the dealer by the rules deals
    // the next, as "Deal" in the window does; the last deal is left in play. For every
    // seated player a deal that counted towards noticing is a trial at the
    // chance his count gives, and one more card he notices is a hit (design
    // §5). Answers the trials and hits at no chance (the grace), between, and
    // at the most, with the hits to expect (the sum of the chances) and their
    // spread (the root of the sum of p(1 - p)), overall and for the two.
    static bool OpRedeal(map<string, string> args, out string detail)
    {
        OZG_Session s = Sess(args, detail);
        if (!s)
            return false;
        PlayerBase host = OZG_Sessions.PlayerOf(s.m_R.HostUid);
        if (!host)
        {
            detail = "redeal: the host is not here";
            return true;
        }
        int n = OZG_VerbOps.Arg(args, "n", "10").ToInt();
        OZG_Settings cfg = OZG_Cfg.Get();
        int top = cfg.NoticeMax;
        int graceTrials = 0;
        int graceHits = 0;
        int rampTrials = 0;
        int rampHits = 0;
        int topTrials = 0;
        int topHits = 0;
        float rampExpect = 0;
        float topExpect = 0;
        float spread = 0;
        array<string> uids = new array<string>();
        array<int> counts = new array<int>();
        array<int> seen = new array<int>();
        int k;
        for (int d = 0; d < n; d++)
        {
            uids.Clear();
            counts.Clear();
            seen.Clear();
            for (k = 0; k < s.m_R.Seats.Count(); k++)
            {
                OZG_SeatRec seat = s.m_R.Seats[k];
                if (seat.St != OZG_Const.SEAT_TAKEN || seat.Uid == "")
                    continue;
                uids.Insert(seat.Uid);
                counts.Insert(s.NoticeDeals(seat.Uid));
                seen.Insert(NoticedIn(s.m_Place, seat.Uid));
            }
            if (s.m_R.St == OZG_Const.ST_PLAYING)
                s.m_R.St = OZG_Const.ST_FINISHED;
            OZG_WAsk ask = new OZG_WAsk();
            ask.PlaceId = s.Id();
            PlayerBase dealing = DealerBody(s);
            if (!dealing)
            {
                detail = "redeal: deal " + d.ToString() + ": the dealer is not here";
                return true;
            }
            string why = s.Ask(dealing, OZG_Const.OP_DEAL, ask);
            if (why != "")
            {
                detail = "redeal: deal " + d.ToString() + " refused " + why;
                return true;
            }
            for (k = 0; k < uids.Count(); k++)
            {
                int now = s.NoticeDeals(uids[k]);
                if (now == counts[k])
                    continue;
                int chance = cfg.NoticeChance(now);
                bool hit = NoticedIn(s.m_Place, uids[k]) > seen[k];
                float p = chance / 100.0;
                spread = spread + p * (1 - p);
                if (chance <= 0)
                {
                    graceTrials++;
                    if (hit)
                        graceHits++;
                }
                else if (chance >= top)
                {
                    topTrials++;
                    topExpect = topExpect + p;
                    if (hit)
                        topHits++;
                }
                else
                {
                    rampTrials++;
                    rampExpect = rampExpect + p;
                    if (hit)
                        rampHits++;
                }
            }
        }
        int trials = graceTrials + rampTrials + topTrials;
        int hits = graceHits + rampHits + topHits;
        float expect = rampExpect + topExpect;
        detail = "redeal " + n.ToString() + ": trials=" + trials.ToString();
        detail = detail + " hits=" + hits.ToString() + " expect=" + F2(expect);
        detail = detail + " sd=" + F2(Math.Sqrt(spread));
        detail = detail + " | grace " + graceTrials.ToString() + "/" + graceHits.ToString();
        detail = detail + " | ramp " + rampTrials.ToString() + "/" + rampHits.ToString();
        detail = detail + " of " + F2(rampExpect);
        detail = detail + " | top " + topTrials.ToString() + "/" + topHits.ToString();
        detail = detail + " of " + F2(topExpect);
        return true;
    }

    // notices id=<place> [seat=<n> | who=me|<id>]: the notices in the head of
    // the view that player would be sent now (the session's own head, design
    // §4.6): a back as "b<seat>:<look>/<sign>" (-1 the top of the stock), a
    // face as "f<card>/<sign>"; with his seat (mine=-1 for one who holds
    // none), the deals that counted towards noticing for him, how many reads
    // the head carries and its length in bytes.
    static bool OpNotices(map<string, string> args, out string detail)
    {
        OZG_Session s = Sess(args, detail);
        if (!s)
            return false;
        string uid;
        string seatArg = OZG_VerbOps.Arg(args, "seat", "");
        if (seatArg != "")
        {
            int no = seatArg.ToInt();
            if (no < 0 || no >= s.m_R.Seats.Count())
            {
                detail = "notices: no seat " + seatArg;
                return true;
            }
            uid = s.m_R.Seats[no].Uid;
        }
        else
        {
            Who(args, uid);
        }
        string head = s.HeadFor(uid);
        OZG_WView v;
        string err;
        if (!JsonFileLoader<OZG_WView>.LoadData(head, v, err) || !v)
        {
            detail = "notices: the head did not read: " + err;
            return true;
        }
        int reads = 0;
        if (v.Reads)
            reads = v.Reads.Count();
        detail = "notices of " + uid + " mine=" + v.Mine.ToString();
        detail = detail + " deals=" + s.NoticeDeals(uid).ToString();
        detail = detail + " reads=" + reads.ToString() + " head=" + head.Length().ToString() + "B:";
        if (!v.Notices || v.Notices.Count() == 0)
        {
            detail = detail + " none";
            return true;
        }
        for (int i = 0; i < v.Notices.Count(); i++)
        {
            OZG_WNotice n = v.Notices[i];
            string one = " f" + n.CardName;
            if (n.CardName == "")
                one = " b" + n.Seat.ToString() + ":" + n.Look.ToString();
            detail = detail + one + "/" + n.Sign.ToString();
        }
        return true;
    }

    // One shake message to one player, as the session sends it.
    static void ShakeNow(string placeId, string uid, string region, string sound)
    {
        PlayerBase p = OZG_Sessions.PlayerOf(uid);
        if (!p || !p.GetIdentity())
            return;
        OZG_WShake w = new OZG_WShake();
        w.PlaceId = placeId;
        w.RegionName = region;
        w.SoundName = sound;
        string body;
        string err;
        JsonFileLoader<OZG_WShake>.MakeData(w, body, err, false);
        OZ_Rpc.ServiceRespond(p.GetIdentity(), OZG_Const.SERVICE, OZG_Const.OP_SHAKE, true, body, "");
    }

    // shake [id=<place>] [region=seat<n>|discards|stock] [sound=<name>]
    // [who=me|<id>] [repeat=<n>] [gap=<ms>]: the card sharp's message to a
    // player who saw a sleight (card sharp's design §9), as the session sends
    // it: his client plays the sound for him alone and, when his window is
    // open on that place, shakes the region. repeat= sends it n times, gap=
    // ms apart (500 by default): long enough for a shot to find a shake.
    static bool OpShake(map<string, string> args, out string detail)
    {
        OZG_Session s = Sess(args, detail);
        if (!s)
            return false;
        string uid;
        PlayerBase p = Who(args, uid);
        if (!p || !p.GetIdentity())
        {
            detail = "shake: nobody is '" + uid + "'";
            return false;
        }
        string region = OZG_VerbOps.Arg(args, "region", "");
        string sound = OZG_VerbOps.Arg(args, "sound", "");
        int repeat = OZG_VerbOps.Arg(args, "repeat", "1").ToInt();
        int gap = OZG_VerbOps.Arg(args, "gap", "500").ToInt();
        ShakeNow(s.Id(), uid, region, sound);
        for (int k = 1; k < repeat; k++)
            GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(ShakeNow, k * gap, false, s.Id(), uid, region, sound);
        detail = "shake sent to " + uid + ": region=" + region + " sound=" + sound;
        if (repeat > 1)
            detail = detail + " x" + repeat.ToString() + " every " + gap.ToString() + " ms";
        return true;
    }

    // sound [id=<place> | in=me] [play=<name>[,<name>..]]: the sound number of
    // a laid-out game (in=me: of the deck in the first player's hands): its
    // count, the sounds it carries now (none once OZG_Sounds.QUIET_MS has
    // passed since its last lot) and its last lot. play= puts up to three
    // sounds on the place, as a change of the game puts them.
    static bool OpSound(map<string, string> args, out string detail)
    {
        int packed;
        string last;
        string what;
        if (OZG_VerbOps.Arg(args, "in", "") == "me")
        {
            PlayerBase me = FirstPlayer();
            OZG_Deck_Base deck;
            if (me)
                deck = OZG_Deck_Base.Cast(me.GetItemInHands());
            if (!deck)
            {
                detail = "sound: no deck in the first player's hands";
                return true;
            }
            packed = deck.OZG_SoundNumber();
            last = deck.OZG_SoundLast();
            what = "deck";
        }
        else
        {
            OZG_Session s = Sess(args, detail);
            if (!s)
                return false;
            if (!s.m_Place)
            {
                detail = "sound: the session has no place";
                return true;
            }
            string play = OZG_VerbOps.Arg(args, "play", "");
            if (play != "")
            {
                array<string> names = new array<string>();
                play.Split(",", names);
                array<int> ids = new array<int>();
                for (int i = 0; i < names.Count(); i++)
                {
                    int id = OZG_Sounds.IdOf(names[i]);
                    if (id > 0)
                        ids.Insert(id);
                }
                s.m_Place.OZG_Hear(ids);
            }
            packed = s.m_Place.OZG_SoundNumber();
            last = s.m_Place.OZG_SoundLast();
            what = "place " + s.Id();
        }
        array<int> now = new array<int>();
        OZG_Sounds.IdsOf(packed, now);
        detail = what + ": count=" + OZG_Sounds.CountOf(packed).ToString();
        detail = detail + " now=" + OZG_Sounds.NamesOf(now) + " last=" + last;
        return true;
    }
}
