// A deck being shuffled, as each client shows it (OZG_ActionShuffle). The clip
// (anims/ozg_deck.asi, made by tools/make_hand_clips.py) has the right hand lift the
// deck out of the left time after time, and each time it is down there a pack of cards
// stays behind. The deck's model is six packs lying on each other (models/src/deck.py):
// those that stayed are hidden on the deck in the right hand and shown on a thing of this
// client's own in the left. Which and when, the clip says by its events; at each of them
// both hands' things lie in one place, so nothing jumps. The server knows nothing of it.
class OZG_ShuffleShow
{
    static const int PACKS = 6;
    // The clip's events: EVENT + n, so many packs are in the left hand; EVENT alone, the
    // deck is whole in the right one. The sounds have events of their own, a little ahead
    // of these (the deck's AnimEvents in config.cpp).
    static const int EVENT = 790100;
    // With no event for so long the shuffling is over, however it ended (ms).
    static const int SILENCE = 900;
    static const int EVERY = 100;

    protected PlayerBase m_Player;
    protected OZG_Deck_Base m_Deck;
    protected EntityAI m_Left;
    protected int m_Heard;

    void OZG_ShuffleShow(PlayerBase player)
    {
        m_Player = player;
    }

    void ~OZG_ShuffleShow()
    {
        End();
    }

    // An event of the clip: so many packs are in the left hand.
    void Step(int packs)
    {
        if (!m_Player)
            return;
        OZG_Deck_Base deck = OZG_Deck_Base.Cast(m_Player.GetHumanInventory().GetEntityInHands());
        if (deck != m_Deck)
            End();
        if (!deck)
            return;
        // A deck of somebody else's, with a model of its own, is shuffled whole.
        if (OZG_WorldShow.ShowClassOf(deck.GetType()) != "OZG_Prop_ozg_deck")
            return;
        m_Deck = deck;
        m_Heard = GetGame().GetTime();
        if (!m_Left)
            MakeLeft();
        for (int i = 0; i < PACKS; i++)
        {
            bool left = i < packs;
            m_Deck.SetSimpleHiddenSelectionState(i, !left);
            if (m_Left)
                m_Left.SetSimpleHiddenSelectionState(i, left);
        }
    }

    // The thing in the left hand hangs on the bone the game keeps there for one, as the
    // deck hangs on the right hand's: its X along the bone's, its Y along the bone's Z.
    protected void MakeLeft()
    {
        int bone = m_Player.GetBoneIndexByName("LeftHand_Dummy");
        if (bone == -1)     // the number of a bone may well be below zero
            return;
        m_Left = EntityAI.Cast(GetGame().CreateObjectEx("OZG_ShufflePack", m_Player.GetPosition(), ECE_LOCAL));
        if (!m_Left)
            return;
        OZG_WorldShow.Paint(m_Left, OZG_ShowThing.Of(m_Deck.GetType(), "0 0 0", 0));
        vector lie[4];
        lie[0] = "1 0 0";
        lie[1] = "0 0 1";
        lie[2] = "0 -1 0";
        lie[3] = "0 0 0";
        m_Left.SetTransform(lie);
        m_Player.AddChild(m_Left, bone);
        GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(Watch, EVERY, true);
    }

    // The shuffling may end anywhere in the clip: a hit, a jump, the deck dropped.
    void Watch()
    {
        bool over = GetGame().GetTime() - m_Heard > SILENCE;
        if (!m_Player || !m_Deck)
            over = true;
        else if (m_Player.GetHumanInventory().GetEntityInHands() != m_Deck)
            over = true;
        if (over)
            End();
    }

    void End()
    {
        if (!GetGame())
            return;
        GetGame().GetCallQueue(CALL_CATEGORY_GAMEPLAY).Remove(Watch);
        if (m_Deck)
        {
            for (int i = 0; i < PACKS; i++)
                m_Deck.SetSimpleHiddenSelectionState(i, true);
        }
        m_Deck = null;
        if (m_Left)
        {
            if (m_Player)
                m_Player.RemoveChild(m_Left);
            GetGame().ObjectDelete(m_Left);
        }
        m_Left = null;
    }
}

modded class PlayerBase
{
    protected ref OZG_ShuffleShow m_OZG_Shuffle;

    // The events of the clips this character plays; the game sounds them, the
    // shuffle's move the cards as well.
    override void OnSoundEvent(string pEventType, string pUserString, int pUserInt)
    {
        super.OnSoundEvent(pEventType, pUserString, pUserInt);
        int packs = pUserInt - OZG_ShuffleShow.EVENT;
        if (packs < 0 || packs > OZG_ShuffleShow.PACKS || GetGame().IsDedicatedServer())
            return;
        if (!m_OZG_Shuffle)
            m_OZG_Shuffle = new OZG_ShuffleShow(this);
        m_OZG_Shuffle.Step(packs);
    }
}
