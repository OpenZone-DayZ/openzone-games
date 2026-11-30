// The paper of a game played for stakes (OZG_StakePaper, stakes-and-games design
// §3) as an item of the mod's own. The game's Paper cannot be read: DayZ keeps
// the note's read action and window but registers neither (reading notes is
// switched off), and the owner asked, 2026-11-30, that no other paper of a
// server become readable -- so the action is this item's alone.

class OZG_GamePaper extends Paper
{
    override void SetActions()
    {
        super.SetActions();
        AddAction(OZG_ActionReadPaper);
    }
}

// What a reading keeps: whether its text went out (server), whether the window
// has been seen open and since when the reader waits for it (client).
class OZG_ReadPaperData : ActionData
{
    bool m_Sent;
    bool m_Opened;
    bool m_Waiting;
    float m_Since;
    bool m_Ending;
}

// The paper held up to the face for as long as it is read (the game's own
// note reading, CMD_ACTIONFB_VIEWNOTE): once it is up, the server sends the
// text; once the action ends, for whatever reason, the window goes too.
class OZG_ActionReadPaperCB : ActionContinuousBaseCB
{
    override void CreateActionComponent()
    {
        EnableStateChangeCallback();
        m_ActionData.m_ActionComponent = new CAContinuousTime(-1.0);
    }

    override void OnStateChange(int pOldState, int pCurrentState)
    {
        if (!m_ActionData || !m_ActionData.m_Player)
            return;
        if (pCurrentState == STATE_NONE)
        {
            if (!GetGame().IsDedicatedServer())
                OZG_ActionReadPaper.CloseWindow();
            return;
        }
        if (pCurrentState == STATE_LOOP_LOOP && GetGame().IsServer())
            OZG_ActionReadPaper.SendText(m_ActionData);
    }
}

// "Read" on the paper in the hands, one click (not held): the paper goes up to
// the face, the server sends its text to the reader, whose window shows it
// (OZG_PaperMenu); shutting the window lowers the paper. The text lives on the
// server only (the note's data is not synchronised), as the game's own notes
// had it.
class OZG_ActionReadPaper : ActionContinuousBase
{
    // How long the raised paper waits for its window before it comes down.
    protected static const float WAIT = 8.0;

    void OZG_ActionReadPaper()
    {
        m_CallbackClass = OZG_ActionReadPaperCB;
        m_CommandUID = DayZPlayerConstants.CMD_ACTIONFB_VIEWNOTE;
        m_FullBody = true;
        m_StanceMask = DayZPlayerConstants.STANCEMASK_CROUCH | DayZPlayerConstants.STANCEMASK_ERECT | DayZPlayerConstants.STANCEMASK_PRONE;
        m_Text = "#STR_OZG_PAPER_READ";
    }

    override void CreateConditionComponents()
    {
        m_ConditionItem = new CCINonRuined();
        m_ConditionTarget = new CCTNone();
    }

    override ActionData CreateActionData()
    {
        return new OZG_ReadPaperData();
    }

    // A click starts it; it lasts until the window is shut, not while a key
    // is held.
    override typename GetInputType()
    {
        return DefaultActionInput;
    }

    override bool HasTarget()
    {
        return false;
    }

    override bool HasProgress()
    {
        return false;
    }

    override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
    {
        return item && item.IsKindOf("OZG_GamePaper");
    }

    // The text to its reader, once a reading.
    static void SendText(ActionData action_data)
    {
        OZG_ReadPaperData data = OZG_ReadPaperData.Cast(action_data);
        if (!data || data.m_Sent || !data.m_Player || !data.m_MainItem)
            return;
        data.m_Sent = true;
        PlayerIdentity id = data.m_Player.GetIdentity();
        if (!id)
            return;
        WrittenNoteData note = data.m_MainItem.GetWrittenNoteData();
        string text = "";
        if (note)
            text = note.GetNoteText();
        OZ_Rpc.ServiceRespond(id, OZG_Const.SERVICE, OZG_Const.OP_PAPER, true, text, "");
    }

    static void CloseWindow()
    {
        UIManager ui = GetGame().GetUIManager();
        if (!ui || !ui.IsMenuOpen(OZG_Const.MENU_PAPER))
            return;
        UIScriptedMenu menu = ui.FindMenu(OZG_Const.MENU_PAPER);
        if (menu)
            menu.Close();
    }

    // The reader's side: the paper comes down once its window has been open
    // and is shut, or when no window came in time.
    override void OnUpdateClient(ActionData action_data)
    {
        super.OnUpdateClient(action_data);
        OZG_ReadPaperData data = OZG_ReadPaperData.Cast(action_data);
        if (!data || data.m_Ending || !data.m_Player)
            return;
        UIManager ui = GetGame().GetUIManager();
        bool open = false;
        if (ui)
            open = ui.IsMenuOpen(OZG_Const.MENU_PAPER);
        if (open)
        {
            data.m_Opened = true;
            return;
        }
        float now = GetGame().GetTickTime();
        if (!data.m_Waiting)
        {
            data.m_Waiting = true;
            data.m_Since = now;
        }
        float waited = now - data.m_Since;
        if (!data.m_Opened && waited < WAIT)
            return;
        data.m_Ending = true;
        ActionManagerClient manager = ActionManagerClient.Cast(data.m_Player.GetActionManager());
        if (manager)
            manager.RequestEndAction();
    }

    // Both sides lower the paper as a held action ends when its key is let go.
    override void OnEndRequest(ActionData action_data)
    {
        ActionContinuousBaseCB callback = ActionContinuousBaseCB.Cast(action_data.m_Callback);
        if (callback)
            callback.UserEndsAction();
    }
}
