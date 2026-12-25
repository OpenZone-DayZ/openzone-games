// A card twirled in the fingers and a deck shuffled in the hands, for show (the owner,
// 2026-12-24: "just flavour"): nothing comes of either but what everybody near sees, and
// the deck's cards stay in the order they were in. One click starts it, the next click
// ends it, and so does whatever ends an action of the game: a sprint, a jump, raised
// hands. The clips are the item's own (anims/ozg_card.asi and ozg_deck.asi, made by
// tools/make_hand_clips.py) in the slots the game's "open the item" command plays: the
// thing turns with the clip itself, so every client sees it and no script moves it.
class OZG_FlourishData : ActionData
{
    // Client: the click that started it is over; the next one ends it.
    bool m_Armed;
    bool m_Ending;
}

class OZG_ActionFlourishCB : ActionContinuousBaseCB
{
    override void CreateActionComponent()
    {
        m_ActionData.m_ActionComponent = new CAContinuousTime(-1.0);
    }
}

class OZG_ActionFlourish : ActionContinuousBase
{
    void OZG_ActionFlourish()
    {
        m_CallbackClass = OZG_ActionFlourishCB;
        m_CommandUID = DayZPlayerConstants.CMD_ACTIONMOD_OPENITEM;
        m_FullBody = false;
        m_StanceMask = DayZPlayerConstants.STANCEMASK_ERECT | DayZPlayerConstants.STANCEMASK_CROUCH;
    }

    override void CreateConditionComponents()
    {
        m_ConditionItem = new CCINonRuined();
        m_ConditionTarget = new CCTNone();
    }

    override ActionData CreateActionData()
    {
        return new OZG_FlourishData();
    }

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

    override void OnUpdateClient(ActionData action_data)
    {
        super.OnUpdateClient(action_data);
        OZG_FlourishData data = OZG_FlourishData.Cast(action_data);
        if (!data || data.m_Ending || !data.m_Player)
            return;
        ActionInput input = GetInput();
        if (!input)
            return;
        bool click = input.JustActivate();
        if (!data.m_Armed)
        {
            if (!click)
                data.m_Armed = true;
            return;
        }
        if (!click)
            return;
        ActionManagerClient manager = ActionManagerClient.Cast(data.m_Player.GetActionManager());
        if (!manager)
            return;
        data.m_Ending = true;
        manager.RequestEndAction();
    }

    // Both sides, at the player's wish to end it.
    override void OnEndRequest(ActionData action_data)
    {
        super.OnEndRequest(action_data);
        ActionContinuousBaseCB callback = ActionContinuousBaseCB.Cast(action_data.m_Callback);
        if (callback)
            callback.UserEndsAction();
    }
}

class OZG_ActionTwirl : OZG_ActionFlourish
{
    void OZG_ActionTwirl()
    {
        m_Text = "#STR_OZG_TWIRL_ACT";
    }

    override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
    {
        return OZG_Card_Base.Cast(item) != null;
    }
}

// The deck in the hands, not laid out: a deck of cards (a board and a can of dice are
// decks to the scripts too) with something in it to shuffle, and not while the place
// to lay it out is being chosen. What moves from hand to hand is OZG_ShuffleShow's.
class OZG_ActionShuffle : OZG_ActionFlourish
{
    void OZG_ActionShuffle()
    {
        m_Text = "#STR_OZG_SHUFFLE_ACT";
    }

    override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
    {
        OZG_Deck_Base deck = OZG_Deck_Base.Cast(item);
        if (!deck || player.IsPlacingLocal() || player.IsPlacingServer())
            return false;
        if (OZG_Decks.KindOf(deck.GetType()) != OZG_Const.SET_CARDS)
            return false;
        return deck.GetInventory().AttachmentCount() > 1;
    }
}
