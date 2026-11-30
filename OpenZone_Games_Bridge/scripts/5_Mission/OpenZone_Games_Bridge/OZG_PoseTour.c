// posetour who=bot1,bot2 secs=5: bots take every sitting pose in turn --
// cross-legged, legs out, by the fire, squatting -- each held `secs` seconds
// once taken, getting up between them; to be watched (the owner's word of
// 2026-11-30: "make the bots take all the sitting poses one after another,
// five seconds apart").
//
// A bot has no client of its own, and the game updates a character's gesture
// manager only for a selected player (PlayerBase.CommandHandler: IsPlayerSelected),
// so a gesture asked for the usual way (a sync juncture, played on the next
// update) never starts on a bot. The server plays it at once instead
// (EmoteManager.PlayEmote, which starts the gesture's command) and ends it the
// same way (EndCallbackCommand). The squat is the crouch stance, asked of the
// movement command.
class OZG_PoseTour
{
    static const int SIT_MS = 3000;    // sitting down or getting up, about
    protected static ref array<string> s_Who;
    protected static int s_Step;
    protected static int s_Ms;
    protected static int s_Tries;

    static bool Op(map<string, string> args, out string detail)
    {
        string list = OZG_VerbOps.Arg(args, "who", "");
        if (list == "")
        {
            detail = "posetour: who=bot1,bot2 [secs=5]";
            return false;
        }
        int secs = OZG_VerbOps.Arg(args, "secs", "5").ToInt();
        if (secs < 1)
            secs = 1;
        s_Who = new array<string>();
        list.Split(",", s_Who);
        s_Ms = secs * 1000;
        s_Step = 0;
        GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).Remove(OZG_PoseTour.Take);
        GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).Remove(OZG_PoseTour.Leave);
        GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).Remove(OZG_PoseTour.Crouch);
        string found = "";
        for (int i = 0; i < s_Who.Count(); i++)
        {
            string uid = s_Who[i];
            if (OZG_Sessions.PlayerOf(uid))
                found = found + " " + uid;
            else
                found = found + " " + uid + "(nobody)";
        }
        Take();
        detail = "posetour:" + found + ": crosslegged, legsout, campfire, squatting, each held " + secs.ToString() + " s";
        return true;
    }

    protected static string Name(int step)
    {
        if (step == 0)
            return "crosslegged";
        if (step == 1)
            return "legsout";
        if (step == 2)
            return "campfire";
        return "squatting";
    }

    // The step's pose, then its end once it has been held.
    static void Take()
    {
        string line = "posetour: " + Name(s_Step) + ":";
        for (int i = 0; i < s_Who.Count(); i++)
        {
            string uid = s_Who[i];
            PlayerBase p = OZG_Sessions.PlayerOf(uid);
            if (!p)
                continue;
            EmoteManager emotes = p.GetEmoteManager();
            if (s_Step >= 3 || !emotes)
                continue;
            int id = EmoteConstants.ID_EMOTE_SITA;
            if (s_Step == 1)
                id = EmoteConstants.ID_EMOTE_SITB;
            else if (s_Step == 2)
                id = EmoteConstants.ID_EMOTE_CAMPFIRE;
            bool can = emotes.CanPlayEmote(id);
            bool played = false;
            if (can)
                played = emotes.PlayEmote(id);
            line = line + " " + uid + " can=" + can.ToString() + " playing=" + played.ToString();
        }
        OZG_Log.Info(line);
        if (s_Step >= 3)
        {
            s_Tries = 0;
            Crouch();
        }
        GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(OZG_PoseTour.Leave, SIT_MS + s_Ms, false);
    }

    // Out of the pose; the next one when the getting up is over.
    static void Leave()
    {
        for (int i = 0; i < s_Who.Count(); i++)
        {
            string uid = s_Who[i];
            PlayerBase p = OZG_Sessions.PlayerOf(uid);
            if (!p)
                continue;
            if (s_Step >= 3)
            {
                HumanCommandMove move = p.GetCommand_Move();
                if (move)
                    move.ForceStance(DayZPlayerConstants.STANCEIDX_ERECT);
                continue;
            }
            EmoteManager emotes = p.GetEmoteManager();
            if (emotes && emotes.IsEmotePlaying())
                emotes.EndCallbackCommand();
        }
        OZG_Log.Info("posetour: " + Name(s_Step) + " left");
        s_Step++;
        if (s_Step <= 3)
            GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(OZG_PoseTour.Take, SIT_MS, false);
    }

    // The crouch, once each bot is in the movement command; tried for four seconds.
    static void Crouch()
    {
        s_Tries++;
        bool waiting = false;
        for (int i = 0; i < s_Who.Count(); i++)
        {
            string uid = s_Who[i];
            PlayerBase p = OZG_Sessions.PlayerOf(uid);
            if (!p)
                continue;
            if (p.IsPlayerInStance(DayZPlayerConstants.STANCEMASK_CROUCH))
                continue;
            HumanCommandMove move = p.GetCommand_Move();
            if (!move)
            {
                waiting = true;
                continue;
            }
            move.ForceStance(DayZPlayerConstants.STANCEIDX_CROUCH);
        }
        if (waiting && s_Tries < 16)
            GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(OZG_PoseTour.Crouch, 250, false);
    }
}
