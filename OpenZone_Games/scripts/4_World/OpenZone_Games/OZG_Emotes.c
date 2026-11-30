// Two doors into the game's gesture manager for the poses at a game
// (5_Mission, OZG_PoseDriver): which gesture is on now, and its end. Both are
// protected in the game (emotemanager.c:148, m_CurrentGestureID).
modded class EmoteManager
{
    int OZG_CurrentGesture()
    {
        return m_CurrentGestureID;
    }

    // A request sent to the server and not answered yet.
    bool OZG_Pending()
    {
        return m_bEmoteIsRequestPending;
    }

    // The gesture on now ends, the way a step of the player ends it.
    void OZG_EndGesture()
    {
        SendEmoteRequestSync(CALLBACK_CMD_END);
    }
}

// The fan of cards is held in every pose at a game. The game lets nothing be
// held to sit with the legs out or by the fire, and hides what is held by the
// fire (emoteclasses.c, EmoteSitB and EmoteCampfireSit); with the fan in the
// hands both are allowed and nothing is hidden. Any other item is as before.
modded class EmoteSitB
{
    override bool EmoteCondition(int stancemask)
    {
        if (m_Player && OZG_Hand.Cast(m_Player.GetItemInHands()))
            return true;
        return super.EmoteCondition(stancemask);
    }
}

modded class EmoteCampfireSit
{
    override bool EmoteCondition(int stancemask)
    {
        if (m_Player && OZG_Hand.Cast(m_Player.GetItemInHands()))
            return true;
        return super.EmoteCondition(stancemask);
    }

    override bool GetHideItemInHands()
    {
        if (m_Player && OZG_Hand.Cast(m_Player.GetItemInHands()))
            return false;
        return super.GetHideItemInHands();
    }
}
