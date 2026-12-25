// The settings of OpenZone Games, with the values the design gives them.
//
// The file is $profile:OpenZone\OZ_Games_Settings.json, loaded and checked by
// the core's loader: a broken file gives a line in the log and the defaults,
// never a server that does not start. What a client needs of it (the poses,
// the radii) rides in the core's sync packet; until that arrives a client
// works with these defaults, which are the same numbers.

// One way of sitting or standing at a game. Poses are settings, not code: an
// admin whose server runs an animation mod adds its gestures by number. A pose
// is its gesture when the game knows that number (the mod that brings it is
// loaded), otherwise its stance. The fan of cards has clips of its own for the
// default poses (anims/ozg_hand.asi): standing, the three sitting gestures and
// the crouch, which with the fan in the hands is a deep squat.
class OZG_Pose
{
    string PoseId;
    string LabelKey;
    int    Kind;      // OZG_Const.KIND_STANDING or KIND_SITTING
    string Stance;    // "erect", "crouch", or "": the stance, or the fallback of a gesture
    int    Gesture;   // the number of a gesture, 0 when the pose is a stance only

    static OZG_Pose Make(string id, string label, int kind, string stance, int gesture)
    {
        OZG_Pose p = new OZG_Pose();
        p.PoseId = id;
        p.LabelKey = label;
        p.Kind = kind;
        p.Stance = stance;
        p.Gesture = gesture;
        return p;
    }

    // A pose made by script out of one the JSON loader allocated: the loader
    // runs no initialiser, and a member the file did not carry is raw memory
    // (the core's rule for every nested object of a config).
    OZG_Pose Copy()
    {
        return Make(PoseId, LabelKey, Kind, Stance, Gesture);
    }
}

class OZG_Settings : OZ_ConfigBase
{
    ref array<ref OZG_Pose> PoseList;
    int   IdleMinutes;      // 0: a place never folds by itself
    int   HostAwayMinutes;
    float ActRadius;        // being present
    float WatchRadius;
    float SeatSpacing;
    float SeatReach;
    float PlaceSpacing;
    int   MarkSeconds;
    int   MaxSeats;
    ref array<string> GameIds;
    int   DebugLog;
    // The game in the world (game in the world design §4.1, §5.1): the fan in a
    // seated player's hands shows his real cards (1) or a hand of its own (0);
    // the place shows the game's real state (1) or only that a game is on (0).
    int   RealCardsInHands;
    int   WorldLook;
    // Marks and studying a card closely (card sharp's design §7; the loupe
    // until 2026-11-25). Cheating 0: nothing can be marked, studied or read.
    int   Cheating;
    int   MarkUses;
    int   MarkSeconds2;
    int   StudySeconds;
    int   MarkKnowers;
    // Noticing (card sharp's design §5, §7): the deals before a player can
    // notice a mark he does not read, the percent his chance grows by every
    // deal after them, and the most it grows to. The server rolls; a client
    // is told none of the three.
    int   NoticeGrace;
    int   NoticeStep;
    int   NoticeMax;
    // Sleights (card sharp's design §6, §7): how many a player may do in one
    // deal; for each kind the percent of the first roll, whether it showed at
    // all; the percent of the second, each other seated player's own, whether
    // he saw one that showed; and how many cards a dealer may choose for his
    // own hand. Cheating 0 stops every sleight.
    int   SleightsPerDeal;
    int   CaughtSlip;
    int   CaughtReplace;
    int   CaughtThrow;
    int   CaughtDeckIn;
    int   CaughtDeckOut;
    int   CaughtPick;
    int   SpotPercent;
    int   DealerPicks;
    // Cheating at a board and with dice (boards and dice design §9, §10): a
    // sleight on the board once in so many minutes a player; the three
    // weights of a load (how often the loaded face comes up, percent); the
    // percent a throw that showed a loaded face is noticed at, times the
    // load's step (1, 2, 3); swaps of a die a player a game, and the percent
    // one shows (each other player then rolls SpotPercent).
    int   BoardSleightMinutes;
    ref array<int> LoadWeights;
    int   NoticeLoaded;
    int   DiceSwaps;
    int   ChanceDiceSwap;
    // Durak: how long a beaten bout lies on the table before it goes to the
    // discards, seconds (the owner, 2026-12-02); 0: at once.
    int   DiscardPauseSeconds;
    // A game of many deals (hold'em, ochko, dice poker, high roll, preferans,
    // bridge) goes on by itself: the next deal comes so many seconds after the
    // last thing done at the table (2026-12-24); 0: it waits for "Deal".
    int   NextDealSeconds;

    void OZG_Settings()
    {
        LoadDefaults();
    }

    // 2: the marks. 3: squatting is SFP's squat where SFP runs. 4: noticing.
    // 5: sleights. 6: the loupe gone, its LoupeSeconds the StudySeconds of
    // studying a card closely. 7: the later games (stakes-and-games design).
    // 8: the pen became the card sharp's kit, good for three marks.
    // 9: the board and dice games (boards and dice design).
    // 10: squatting is the mod's own squat, the crouch the fan's own clip
    // plays; SFP's squat gesture is no longer asked for.
    // 11: a place nobody sits at folds after five minutes, not thirty, and
    // noticing marks begins after one deal, not five (the owner, 2026-12-01).
    // 12: the game in the world: RealCardsInHands, WorldLook (the owner,
    // 2026-12-01).
    // 13: durak's pause before the discards, DiscardPauseSeconds (the owner,
    // 2026-12-02).
    // 14: the next deal comes by itself, NextDealSeconds (2026-12-24).
    override int LatestVersion()
    {
        return 14;
    }

    // Every game of the mod, the order the host steps through them in (only
    // the games of a place's own set are offered there).
    static void AllGames(array<string> into)
    {
        into.Clear();
        into.Insert("durak");
        into.Insert("ochko");
        into.Insert("poker");
        into.Insert("preferans");
        into.Insert("bridge");
        NewIn9(into);
    }

    // The games version 9 brought: the board and dice games.
    static void NewIn9(array<string> into)
    {
        into.Insert("chess");
        into.Insert("draughts");
        into.Insert("giveaway");
        into.Insert("corners");
        into.Insert("nardy_long");
        into.Insert("nardy_short");
        into.Insert("thousand");
        into.Insert("dicepoker");
        into.Insert("pig");
        into.Insert("highroll");
        into.Insert("perudo");
    }

    // The loupe's length as a file of version 5 or older wrote it, read off
    // the file's text (the class no longer has the field, so the loader drops
    // it); -1 when the file has none.
    protected static int OldLoupeSeconds()
    {
        FileHandle f = OpenFile(OZG_Cfg.PATH, FileMode.READ);
        if (f == 0)
            return -1;
        string text = "";
        string line;
        while (FGets(f, line) >= 0)
            text = text + line + " ";
        CloseFile(f);
        string key = "\"LoupeSeconds\"";
        int at = text.IndexOf(key);
        if (at < 0)
            return -1;
        string rest = text.Substring(at + key.Length(), text.Length() - at - key.Length());
        int colon = rest.IndexOf(":");
        if (colon < 0)
            return -1;
        rest = rest.Substring(colon + 1, rest.Length() - colon - 1);
        rest = rest.Trim();
        string digits = "";
        string nums = "0123456789";
        for (int i = 0; i < rest.Length(); i++)
        {
            string c = rest.Substring(i, 1);
            if (nums.IndexOf(c) < 0)
                break;
            digits = digits + c;
        }
        if (digits == "")
            return -1;
        return digits.ToInt();
    }

    protected void DefaultSleights()
    {
        SleightsPerDeal = 3;
        CaughtSlip = 30;
        CaughtReplace = 25;
        CaughtThrow = 30;
        CaughtDeckIn = 20;
        CaughtDeckOut = 20;
        CaughtPick = 25;
        SpotPercent = 50;
        DealerPicks = 2;
    }

    protected void DefaultPoses()
    {
        PoseList = new array<ref OZG_Pose>();
        PoseList.Insert(OZG_Pose.Make("standing", "STR_OZG_POSE_STANDING", OZG_Const.KIND_STANDING, "erect", 0));
        PoseList.Insert(OZG_Pose.Make("crosslegged", "STR_OZG_POSE_CROSSLEGGED", OZG_Const.KIND_SITTING, "", 14));
        PoseList.Insert(OZG_Pose.Make("legsout", "STR_OZG_POSE_LEGSOUT", OZG_Const.KIND_SITTING, "", 15));
        PoseList.Insert(OZG_Pose.Make("campfire", "STR_OZG_POSE_CAMPFIRE", OZG_Const.KIND_SITTING, "", 13));
        PoseList.Insert(OZG_Pose.Make("squatting", "STR_OZG_POSE_SQUATTING", OZG_Const.KIND_SITTING, "crouch", 0));
    }

    override void LoadDefaults()
    {
        Version = LatestVersion();
        DefaultPoses();
        IdleMinutes = 5;
        HostAwayMinutes = 3;
        ActRadius = 3.0;
        WatchRadius = 5.0;
        SeatSpacing = 0.7;
        SeatReach = 0.6;
        PlaceSpacing = 2.0;
        MarkSeconds = 20;
        MaxSeats = 8;
        GameIds = new array<string>();
        AllGames(GameIds);
        DebugLog = 0;
        RealCardsInHands = 1;
        WorldLook = 1;
        Cheating = 1;
        MarkUses = 3;
        MarkSeconds2 = 8;
        StudySeconds = 5;
        MarkKnowers = 16;
        NoticeGrace = 1;
        NoticeStep = 4;
        NoticeMax = 40;
        DiscardPauseSeconds = 3;
        NextDealSeconds = 10;
        DefaultSleights();
        DefaultDiceCheats();
    }

    protected void DefaultDiceCheats()
    {
        BoardSleightMinutes = 5;
        LoadWeights = new array<int>();
        LoadWeights.Insert(30);
        LoadWeights.Insert(50);
        LoadWeights.Insert(70);
        NoticeLoaded = 4;
        DiceSwaps = 2;
        ChanceDiceSwap = 30;
    }

    // The step (1, 2, 3) of a load's weight: the nearest of LoadWeights.
    int LoadStep(int weight)
    {
        int best = 1;
        int gap = 1000;
        for (int i = 0; i < LoadWeights.Count() && i < 3; i++)
        {
            int d = LoadWeights[i] - weight;
            if (d < 0)
                d = -d;
            if (d < gap)
            {
                gap = d;
                best = i + 1;
            }
        }
        return best;
    }

    override bool Migrate(int from)
    {
        // Version 1 had no marks: their defaults.
        if (from < 2)
        {
            Cheating = 1;
            MarkUses = 3;
            MarkSeconds2 = 8;
            StudySeconds = 5;
            MarkKnowers = 16;
        }
        // Version 2's squatting was a crouch alone: it takes SFP's squat,
        // the crouch staying its fallback.
        if (from < 3 && PoseList)
        {
            for (int i = 0; i < PoseList.Count(); i++)
            {
                OZG_Pose p = PoseList[i];
                if (p && p.PoseId == "squatting" && p.Gesture == 0)
                    p.Gesture = OZG_Const.GESTURE_SFP_SQUAT;
            }
        }
        // Version 3 had no noticing: its defaults.
        if (from < 4)
        {
            NoticeGrace = 5;
            NoticeStep = 4;
            NoticeMax = 40;
        }
        // Version 4 had no sleights: their defaults.
        if (from < 5)
            DefaultSleights();
        // Version 5 had the loupe: studying a card takes its time.
        if (from < 6)
        {
            int loupe = OldLoupeSeconds();
            if (loupe > 0)
                StudySeconds = loupe;
        }
        // Version 6 knew durak alone: the later games join the list.
        if (from < 7)
        {
            if (!GameIds)
                GameIds = new array<string>();
            array<string> all = new array<string>();
            AllGames(all);
            for (int g = 0; g < all.Count(); g++)
            {
                if (GameIds.Find(all[g]) < 0)
                    GameIds.Insert(all[g]);
            }
        }
        // Version 7's tool was a pen good for twenty marks; the kit that took
        // its place is good for three. A number an admin chose stays his.
        if (from < 8 && MarkUses == 20)
            MarkUses = 3;
        // Version 8 knew the card games alone: the board and dice games join
        // the list.
        if (from < 9)
        {
            if (!GameIds)
                GameIds = new array<string>();
            DefaultDiceCheats();
            array<string> added = new array<string>();
            NewIn9(added);
            for (int n = 0; n < added.Count(); n++)
            {
                if (GameIds.Find(added[n]) < 0)
                    GameIds.Insert(added[n]);
            }
        }
        // Version 9's squatting asked for SFP's squat gesture, which hides what
        // is held: the mod's own squat is the crouch with the fan's own clip.
        // A gesture an admin chose stays his.
        if (from < 10 && PoseList)
        {
            for (int q = 0; q < PoseList.Count(); q++)
            {
                OZG_Pose sq = PoseList[q];
                if (sq && sq.PoseId == "squatting" && sq.Gesture == OZG_Const.GESTURE_SFP_SQUAT)
                    sq.Gesture = 0;
            }
        }
        // Version 10's defaults were thirty minutes for a place nobody sits at
        // and five deals before noticing; they are five and one now. A number an
        // admin chose stays his.
        if (from < 11)
        {
            if (IdleMinutes == 30)
                IdleMinutes = 5;
            if (NoticeGrace == 5)
                NoticeGrace = 1;
        }
        // Version 11 had neither: on, as the owner wants them.
        if (from < 12)
        {
            RealCardsInHands = 1;
            WorldLook = 1;
        }
        // Version 12 had no pause before the discards: three seconds.
        if (from < 13)
            DiscardPauseSeconds = 3;
        // Version 13 waited for "Deal" after every deal: ten seconds.
        if (from < 14)
            NextDealSeconds = 10;
        Version = LatestVersion();
        return true;
    }

    protected static bool IsPercent(int value)
    {
        return value >= 0 && value <= 100;
    }

    // Called by the loader straight after the read, and by whoever builds a
    // settings object by hand: numbers a file may not carry are put right, and
    // everything nested is made anew by script.
    override void Validate(out int warnings)
    {
        warnings = 0;

        array<ref OZG_Pose> poses = new array<ref OZG_Pose>();
        if (PoseList)
        {
            for (int i = 0; i < PoseList.Count(); i++)
            {
                OZG_Pose p = PoseList[i];
                if (!p)
                    continue;
                OZG_Pose made = p.Copy();
                bool known = made.Kind == OZG_Const.KIND_STANDING || made.Kind == OZG_Const.KIND_SITTING;
                if (made.PoseId == "" || !known)
                {
                    warnings++;
                    continue;
                }
                if (made.Gesture < 0)
                    made.Gesture = 0;
                poses.Insert(made);
            }
        }
        PoseList = poses;
        if (PoseList.Count() == 0)
        {
            warnings++;
            DefaultPoses();
        }

        array<string> games = new array<string>();
        if (GameIds)
        {
            for (int g = 0; g < GameIds.Count(); g++)
            {
                if (GameIds[g] != "")
                    games.Insert(GameIds[g]);
            }
        }
        GameIds = games;

        if (IdleMinutes < 0)
        {
            IdleMinutes = 0;
            warnings++;
        }
        if (HostAwayMinutes < 1)
        {
            HostAwayMinutes = 3;
            warnings++;
        }
        if (ActRadius < 1.5)
        {
            ActRadius = 3.0;
            warnings++;
        }
        if (WatchRadius < ActRadius)
        {
            WatchRadius = ActRadius + 2.0;
            warnings++;
        }
        if (SeatSpacing < 0.4)
        {
            SeatSpacing = 0.7;
            warnings++;
        }
        if (SeatReach < 0.3)
        {
            SeatReach = 0.6;
            warnings++;
        }
        if (PlaceSpacing < 1.0)
        {
            PlaceSpacing = 2.0;
            warnings++;
        }
        if (MarkSeconds < 5)
        {
            MarkSeconds = 20;
            warnings++;
        }
        if (DiscardPauseSeconds < 0 || DiscardPauseSeconds > 30)
        {
            DiscardPauseSeconds = 3;
            warnings++;
        }
        if (NextDealSeconds < 0 || NextDealSeconds > 120)
        {
            NextDealSeconds = 10;
            warnings++;
        }
        if (MaxSeats < 2 || MaxSeats > 12)
        {
            MaxSeats = 8;
            warnings++;
        }
        if (Cheating != 0)
            Cheating = 1;
        if (MarkUses < 1)
        {
            MarkUses = 3;
            warnings++;
        }
        if (MarkSeconds2 < 1)
        {
            MarkSeconds2 = 8;
            warnings++;
        }
        if (StudySeconds < 1)
        {
            StudySeconds = 5;
            warnings++;
        }
        if (MarkKnowers < 2)
        {
            MarkKnowers = 16;
            warnings++;
        }
        // Noticing: no grace below none, a percent from 0 to 100. A step or a
        // most of 0 is noticing switched off with marking left on.
        if (NoticeGrace < 0)
        {
            NoticeGrace = 1;
            warnings++;
        }
        if (NoticeStep < 0 || NoticeStep > 100)
        {
            NoticeStep = 4;
            warnings++;
        }
        if (NoticeMax < 0 || NoticeMax > 100)
        {
            NoticeMax = 40;
            warnings++;
        }
        // Sleights: none below none, every chance a percent. 0 sleights a
        // deal is sleights switched off with marking left on; a chance of 0
        // is a sleight nobody ever sees, 100 one that always shows.
        if (SleightsPerDeal < 0)
        {
            SleightsPerDeal = 3;
            warnings++;
        }
        if (!IsPercent(CaughtSlip))
        {
            CaughtSlip = 30;
            warnings++;
        }
        if (!IsPercent(CaughtReplace))
        {
            CaughtReplace = 25;
            warnings++;
        }
        if (!IsPercent(CaughtThrow))
        {
            CaughtThrow = 30;
            warnings++;
        }
        if (!IsPercent(CaughtDeckIn))
        {
            CaughtDeckIn = 20;
            warnings++;
        }
        if (!IsPercent(CaughtDeckOut))
        {
            CaughtDeckOut = 20;
            warnings++;
        }
        if (!IsPercent(CaughtPick))
        {
            CaughtPick = 25;
            warnings++;
        }
        if (!IsPercent(SpotPercent))
        {
            SpotPercent = 50;
            warnings++;
        }
        if (DealerPicks < 0)
        {
            DealerPicks = 2;
            warnings++;
        }
        if (BoardSleightMinutes < 0)
        {
            BoardSleightMinutes = 5;
            warnings++;
        }
        bool weights = LoadWeights && LoadWeights.Count() == 3;
        array<int> loads = new array<int>();
        if (weights)
        {
            for (int lw = 0; lw < 3; lw++)
            {
                int load = LoadWeights[lw];
                if (load < 1 || load > 100)
                    weights = false;
                loads.Insert(load);
            }
        }
        if (!weights)
        {
            loads.Clear();
            loads.Insert(30);
            loads.Insert(50);
            loads.Insert(70);
            warnings++;
        }
        LoadWeights = loads;
        if (!IsPercent(NoticeLoaded))
        {
            NoticeLoaded = 4;
            warnings++;
        }
        if (DiceSwaps < 0)
        {
            DiceSwaps = 2;
            warnings++;
        }
        if (!IsPercent(ChanceDiceSwap))
        {
            ChanceDiceSwap = 30;
            warnings++;
        }
        if (DebugLog != 0)
            DebugLog = 1;
        if (RealCardsInHands != 0)
            RealCardsInHands = 1;
        if (WorldLook != 0)
            WorldLook = 1;
    }

    // The first roll of a sleight's kind (OZG_Const.SLEIGHT_*): the percent
    // that it showed at all.
    int CaughtOf(string kind)
    {
        if (kind == OZG_Const.SLEIGHT_SLIP)
            return CaughtSlip;
        if (kind == OZG_Const.SLEIGHT_SWAP)
            return CaughtReplace;
        if (kind == OZG_Const.SLEIGHT_THROW)
            return CaughtThrow;
        if (kind == OZG_Const.SLEIGHT_DECK_IN)
            return CaughtDeckIn;
        if (kind == OZG_Const.SLEIGHT_DECK_OUT)
            return CaughtDeckOut;
        if (kind == OZG_Const.SLEIGHT_PICK)
            return CaughtPick;
        return 0;
    }

    // The poses of one kind, in the order of the file.
    void PosesOf(int kind, array<ref OZG_Pose> into)
    {
        into.Clear();
        for (int i = 0; i < PoseList.Count(); i++)
        {
            OZG_Pose p = PoseList[i];
            if (p && p.Kind == kind)
                into.Insert(p);
        }
    }

    bool GameOn(string gameId)
    {
        return GameIds.Find(gameId) >= 0;
    }

    // The chance, in percent, that a player notices one more marked card
    // after `deals` deals that counted (design §5):
    // min(NoticeMax, max(0, deals - NoticeGrace) * NoticeStep).
    int NoticeChance(int deals)
    {
        int over = deals - NoticeGrace;
        if (over < 0)
            over = 0;
        int chance = over * NoticeStep;
        if (chance > NoticeMax)
            chance = NoticeMax;
        return chance;
    }
}

// What a client is told of the settings: the numbers in one extra of the
// core's sync packet, and one extra a pose.
class OZG_ClientCfg
{
    float ActRadius;
    float WatchRadius;
    float SeatReach;
    int   MarkSeconds;
    int   PoseCount;
    int   Cheating;
    int   MarkSeconds2;
    int   StudySeconds;
    // What the windows word for a player (2026-11-27): the wait between sleights on a
    // board (the board window's rule line) and how often a load of each step shows its
    // face (the swap's and the kit's "N of 10 throws"). -1: not told -- a server that
    // sends less leaves the client its own.
    int   BoardSleightMinutes;
    int   LoadWeight1;
    int   LoadWeight2;
    int   LoadWeight3;

    void OZG_ClientCfg()
    {
        BoardSleightMinutes = -1;
        LoadWeight1 = -1;
        LoadWeight2 = -1;
        LoadWeight3 = -1;
    }
}

// The settings in force on this machine.
class OZG_Cfg
{
    static const string PATH = "$profile:OpenZone\\OZ_Games_Settings.json";
    static const string TAG = "games settings";
    static const string ADMIN_NAME = "games_settings";
    static const string ADMIN_OWNER = "games";

    // The keys of the core's sync packet.
    static const string SYNC_CFG = "games.cfg";
    static const string SYNC_POSE = "games.pose.";

    private static ref OZG_Settings s_Now;
    private static int s_Problems;

    static OZG_Settings Get()
    {
        if (!s_Now)
            s_Now = new OZG_Settings();
        return s_Now;
    }

    static void Put(OZG_Settings fresh)
    {
        if (!fresh)
            return;
        s_Now = fresh;
    }

    static void Reset()
    {
        s_Now = null;
        s_Problems = 0;
    }

    // What the last load had to put right.
    static int Problems()
    {
        return s_Problems;
    }

    // Server: the file, read and checked by the core's loader.
    static void ServerLoad()
    {
        OZG_Settings fresh = new OZG_Settings();
        OZ_ConfigLoader<OZG_Settings>.Load(PATH, TAG, fresh);
        s_Problems = OZ_ConfigProblems.Of(TAG);
        Put(fresh);
    }

    // Server: what a client needs, into the core's sync packet.
    static void Fill(OZ_SyncPayload p)
    {
        OZG_Settings now = Get();
        OZG_ClientCfg c = new OZG_ClientCfg();
        c.ActRadius = now.ActRadius;
        c.WatchRadius = now.WatchRadius;
        c.SeatReach = now.SeatReach;
        c.MarkSeconds = now.MarkSeconds;
        c.PoseCount = now.PoseList.Count();
        c.Cheating = now.Cheating;
        c.MarkSeconds2 = now.MarkSeconds2;
        c.StudySeconds = now.StudySeconds;
        c.BoardSleightMinutes = now.BoardSleightMinutes;
        if (now.LoadWeights && now.LoadWeights.Count() == 3)
        {
            c.LoadWeight1 = now.LoadWeights[0];
            c.LoadWeight2 = now.LoadWeights[1];
            c.LoadWeight3 = now.LoadWeights[2];
        }
        string text;
        string err;
        JsonFileLoader<OZG_ClientCfg>.MakeData(c, text, err, false);
        OZ_SyncExtras.Put(p, SYNC_CFG, text);
        for (int i = 0; i < now.PoseList.Count(); i++)
        {
            string pose;
            JsonFileLoader<OZG_Pose>.MakeData(now.PoseList[i], pose, err, false);
            OZ_SyncExtras.Put(p, SYNC_POSE + i.ToString(), pose);
        }
    }

    // Client: how many poses the numbers' extra names; -1 when it does not
    // read.
    static int PoseCountOf(string text)
    {
        if (text == "")
            return -1;
        OZG_ClientCfg c = new OZG_ClientCfg();
        string err;
        if (!JsonFileLoader<OZG_ClientCfg>.LoadData(text, c, err) || !c)
            return -1;
        return c.PoseCount;
    }

    // Client: the settings out of the core's sync packet -- the numbers'
    // extra, and one text a pose.
    static void TakeSync(string text, array<string> poseTexts)
    {
        if (text == "")
            return;
        OZG_ClientCfg c = new OZG_ClientCfg();
        string err;
        if (!JsonFileLoader<OZG_ClientCfg>.LoadData(text, c, err) || !c)
            return;

        OZG_Settings fresh = new OZG_Settings();
        fresh.ActRadius = c.ActRadius;
        fresh.WatchRadius = c.WatchRadius;
        fresh.SeatReach = c.SeatReach;
        fresh.MarkSeconds = c.MarkSeconds;
        fresh.Cheating = c.Cheating;
        fresh.MarkSeconds2 = c.MarkSeconds2;
        fresh.StudySeconds = c.StudySeconds;
        if (c.BoardSleightMinutes >= 0)
            fresh.BoardSleightMinutes = c.BoardSleightMinutes;
        if (c.LoadWeight1 > 0 && c.LoadWeight2 > 0 && c.LoadWeight3 > 0)
        {
            array<int> loads = new array<int>();
            loads.Insert(c.LoadWeight1);
            loads.Insert(c.LoadWeight2);
            loads.Insert(c.LoadWeight3);
            fresh.LoadWeights = loads;
        }
        array<ref OZG_Pose> poses = new array<ref OZG_Pose>();
        for (int i = 0; i < poseTexts.Count(); i++)
        {
            if (poseTexts[i] == "")
                continue;
            OZG_Pose pose = new OZG_Pose();
            if (JsonFileLoader<OZG_Pose>.LoadData(poseTexts[i], pose, err) && pose)
                poses.Insert(pose.Copy());
        }
        if (poses.Count() > 0)
            fresh.PoseList = poses;
        int warnings;
        fresh.Validate(warnings);
        Put(fresh);
    }
}
