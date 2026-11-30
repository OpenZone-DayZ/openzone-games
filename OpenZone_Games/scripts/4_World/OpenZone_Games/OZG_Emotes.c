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
// hands both are allowed and nothing is hidden. So with the squat's empty
// hands (OZG_Rest, invisible: sitting down from the squat). Any other item is
// as before.
class OZG_HeldAtGame
{
    static bool Is(PlayerBase p)
    {
        if (!p)
            return false;
        EntityAI held = p.GetItemInHands();
        if (OZG_Hand.Cast(held) || OZG_Rest.Cast(held))
            return true;
        return false;
    }
}

modded class EmoteSitB
{
    override bool EmoteCondition(int stancemask)
    {
        if (OZG_HeldAtGame.Is(m_Player))
            return true;
        return super.EmoteCondition(stancemask);
    }
}

modded class EmoteCampfireSit
{
    override bool EmoteCondition(int stancemask)
    {
        if (OZG_HeldAtGame.Is(m_Player))
            return true;
        return super.EmoteCondition(stancemask);
    }

    override bool GetHideItemInHands()
    {
        if (OZG_HeldAtGame.Is(m_Player))
            return false;
        return super.GetHideItemInHands();
    }
}
