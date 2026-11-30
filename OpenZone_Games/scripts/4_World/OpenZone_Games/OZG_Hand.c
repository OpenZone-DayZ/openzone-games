// The fan of cards in a player's hands, which everybody near sees.
//
// The server puts it into the hands of a present seated player who has cards
// and whose hands are empty (OZG_Session.Fans). It shows up to eight cards, as
// many as he holds, backs outwards, in the back of the deck the game was laid
// out from. Their faces, towards the holder, are pictures of single cards in
// the deck's look, a hand drawn by the fan's own number and sorted as hands
// are held: not the cards he holds -- the same faces show on every client, so
// whoever stands behind him learns nothing.
//
// It is never in the way: it can be dropped or swapped like any item, and
// whenever it leaves those hands, for any reason, it deletes itself a moment
// later. It comes back when the hands are empty again. Its class is of scope
// 1, so the world's storage never keeps one.
class OZG_Hand extends ItemBase
{
    static const int CARDS = 8;
    // A face's name: rank, then suit; the suits in the order a hand is sorted
    // in, so that the colours take turns.
    static const string RANKS = "23456789TJQKA";
    static const string SUITS = "shcd";

    protected int m_OZG_Cards;
    protected int m_OZG_DeckNo;

    // Client: what is drawn now.
    protected int m_OZG_ShownCards;
    protected int m_OZG_ShownDeck;

    void OZG_Hand()
    {
        m_OZG_DeckNo = -1;
        m_OZG_ShownCards = -1;
        m_OZG_ShownDeck = -2;
        RegisterNetSyncVariableInt("m_OZG_Cards", 0, CARDS);
        RegisterNetSyncVariableInt("m_OZG_DeckNo", -1, 126);
    }

    // Server: how many cards the fan shows, and whose deck's back.
    void OZG_Set(int cards, int deckNo)
    {
        if (cards < 0)
            cards = 0;
        if (cards > CARDS)
            cards = CARDS;
        if (cards == m_OZG_Cards && deckNo == m_OZG_DeckNo)
            return;
        m_OZG_Cards = cards;
        m_OZG_DeckNo = deckNo;
        SetSynchDirty();
    }

    override void EEInit()
    {
        super.EEInit();
        OZG_Show();
    }

    override void OnVariablesSynchronized()
    {
        super.OnVariablesSynchronized();
        OZG_Show();
    }

    // The cards a player does not hold are blanked: a run in the middle of
    // the fan stays, so three cards are the three middle ones.
    protected void OZG_Show()
    {
        if (GetGame().IsDedicatedServer())
            return;
        if (m_OZG_ShownCards == m_OZG_Cards && m_OZG_ShownDeck == m_OZG_DeckNo)
            return;
        // Until the server has said how many, the fan is as its config made
        // it.
        if (m_OZG_Cards <= 0)
            return;
        m_OZG_ShownCards = m_OZG_Cards;
        m_OZG_ShownDeck = m_OZG_DeckNo;

        string deckClass = OZG_Decks.ClassOf(m_OZG_DeckNo);
        string sheet = OZG_Decks.SheetOf(deckClass);
        int look = OZG_Decks.LookOfDeck(deckClass);
        array<string> faces = new array<string>();
        OZG_Faces(faces);
        TStringArray own = GetHiddenSelectionsTextures();
        TStringArray mats = GetHiddenSelectionsMaterials();
        int first = (CARDS - m_OZG_Cards) / 2;
        int shown = 0;
        for (int i = 0; i < CARDS; i++)
        {
            int number = i + 1;
            int at = GetHiddenSelectionIndex("card" + number.ToString());
            int faceAt = GetHiddenSelectionIndex("face" + number.ToString());
            if (at < 0)
                continue;
            bool on = i >= first && i < first + m_OZG_Cards;
            // Shown or hidden through the config's simpleHiddenSelections (card1..8,
            // then face1..8): an empty texture hid a back, but a face so emptied drew
            // the model's own picture (seen on the stand, 2026-11-30).
            SetSimpleHiddenSelectionState(i, on);
            SetSimpleHiddenSelectionState(CARDS + i, on);
            if (!on)
                continue;
            string texture = sheet;
            if (texture == "" && own && at < own.Count())
                texture = own[at];
            SetObjectTexture(at, texture);
            if (mats && at < mats.Count())
                SetObjectMaterial(at, mats[at]);
            if (faceAt >= 0)
            {
                string face = faces[i];
                string picture = OZG_Decks.CardFaceAt(look, face);
                // A look that names no single cards: the first look's.
                if (picture == "")
                    picture = OZG_Decks.CardFaceAt(0, face);
                if (picture != "")
                {
                    SetObjectTexture(faceAt, picture);
                    if (mats && faceAt < mats.Count())
                        SetObjectMaterial(faceAt, mats[faceAt]);
                }
            }
            shown++;
        }
        OZG_Log.Dbg("fan: " + shown.ToString() + " of " + m_OZG_Cards.ToString() + " cards shown, sheet '" + sheet + "'");
    }

    // The faces the fan shows, one a card from its left: CARDS cards of the
    // fifty-two, drawn by the fan's network number (the same on every client)
    // and sorted by suit, then rank.
    protected void OZG_Faces(array<string> into)
    {
        int low;
        int high;
        GetNetworkID(low, high);
        int seed = low * 31 + high + m_OZG_DeckNo * 7 + 1;
        array<int> picked = new array<int>();
        int tries = 0;
        while (picked.Count() < CARDS && tries < 1000)
        {
            tries++;
            seed = seed * 1103515245 + 12345;
            int drawn = (seed >> 16) & 32767;
            int card = drawn % 52;
            if (picked.Find(card) < 0)
                picked.Insert(card);
        }
        // Should the draw ever stall, the rest of the deck in order.
        for (int c = 0; picked.Count() < CARDS && c < 52; c++)
        {
            if (picked.Find(c) < 0)
                picked.Insert(c);
        }
        picked.Sort();
        for (int k = 0; k < picked.Count(); k++)
        {
            int at = picked[k];
            int suit = at / 13;
            int rank = at % 13;
            string name = RANKS.Get(rank);
            name = name + SUITS.Get(suit);
            into.Insert(name);
        }
    }

    // Out of the hands, for any reason: gone a moment later.
    override void EEItemLocationChanged(notnull InventoryLocation oldLoc, notnull InventoryLocation newLoc)
    {
        super.EEItemLocationChanged(oldLoc, newLoc);
        if (!GetGame() || !GetGame().IsServer())
            return;
        if (newLoc.GetType() != InventoryLocationType.HANDS)
            GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(OZG_Vanish, 100, false);
    }

    void OZG_Vanish()
    {
        InventoryLocation now = new InventoryLocation();
        if (GetInventory() && GetInventory().GetCurrentInventoryLocation(now))
        {
            if (now.GetType() == InventoryLocationType.HANDS)
                return;
        }
        GetGame().ObjectDelete(this);
    }

    // Nothing an item's own actions should offer on it.
    override void SetActions()
    {
    }

    override bool CanPutInCargo(EntityAI parent)
    {
        return false;
    }

    override bool CanPutAsAttachment(EntityAI parent)
    {
        return false;
    }

    override bool IsInventoryVisible()
    {
        return false;
    }
}

// The empty hands of a player squatting at a game with no fan in them: a board
// or dice game, cards before the deal (the owner, 2026-12-01: "for boards and
// dice our own squat without the fan is enough"). The game has no squat of its
// own, and its crouch is changed nowhere else: the server puts this invisible
// thing (the game's empty model) into such a player's empty hands while he
// squats at his seat (OZG_Session.Fans), and its animation set
// (anims/ozg_rest.asi) plays the mod's squat for the crouch, the game's own
// empty-handed clips for standing still and by the fire; the other sitting
// gestures are the game's as they are. Like the fan it is never in the way:
// whenever it leaves the hands it deletes itself a moment later, and anything
// taken into them takes its place. Of scope 1: the world never keeps one.
class OZG_Rest extends ItemBase
{
    override void EEItemLocationChanged(notnull InventoryLocation oldLoc, notnull InventoryLocation newLoc)
    {
        super.EEItemLocationChanged(oldLoc, newLoc);
        if (!GetGame() || !GetGame().IsServer())
            return;
        if (newLoc.GetType() != InventoryLocationType.HANDS)
            GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(OZG_Vanish, 100, false);
    }

    void OZG_Vanish()
    {
        InventoryLocation now = new InventoryLocation();
        if (GetInventory() && GetInventory().GetCurrentInventoryLocation(now))
        {
            if (now.GetType() == InventoryLocationType.HANDS)
                return;
        }
        GetGame().ObjectDelete(this);
    }

    override void SetActions()
    {
    }

    override bool CanPutInCargo(EntityAI parent)
    {
        return false;
    }

    override bool CanPutAsAttachment(EntityAI parent)
    {
        return false;
    }

    override bool IsInventoryVisible()
    {
        return false;
    }
}

// How the mod's hand-held things are held. The fan has an animation set of its
// own (anims/ozg_hand.asi, its clips made by tools/make_fan_clips.py from the
// game's): standing, sitting cross-legged, legs out or by the fire, and
// squatting, the fan is held up before the chest with its faces turned to the
// holder. Four grips are our own (anims/grips, made by tools/make_grips.py: a
// game grip's fingers, our thing put in them): the fan sits in the middle of the
// hand, its pivot under the thumb, its backs on the fingers' tips (the paper's
// grip held it by its edge); the folded
// board hangs beside the thigh by its long top edge; a die is pinched between
// the thumb and the index finger by its middle, a chess piece or a disc by its
// base (the game's default grip, an apple's, held them beside the fist). The
// others borrow the game's poses: the deck as the matchbox, which stands in its
// model as the deck does; one card as the punched card, held by its end; the
// card sharp's kit as the tuna can, which stands in its model as the kit does;
// the can of dice as a can of food, held as the can of beans is (models/README.md).
// The invisible OZG_Rest has a set of its own (anims/ozg_rest.asi: the squat with
// the hands empty) and a grip whose fingers are the empty hand's.
modded class ModItemRegisterCallbacks
{
    override void RegisterOneHanded(DayZPlayerType pType, DayzPlayerItemBehaviorCfg pBehavior)
    {
        super.RegisterOneHanded(pType, pBehavior);
        string oneHanded = "dz/anims/workspaces/player/player_main/player_main_1h.asi";
        pType.AddItemInHandsProfileIK("OZG_Hand", "OpenZone_Games/anims/ozg_hand.asi", pBehavior, "OpenZone_Games/anims/grips/ozg_grip_fan.anm");
        pType.AddItemInHandsProfileIK("OZG_Rest", "OpenZone_Games/anims/ozg_rest.asi", pBehavior, "OpenZone_Games/anims/grips/ozg_grip_rest.anm");
        pType.AddItemInHandsProfileIK("OZG_Deck_Base", oneHanded, pBehavior, "dz/anims/anm/player/ik/gear/Matchbox.anm");
        pType.AddItemInHandsProfileIK("OZG_Card_Base", oneHanded, pBehavior, "dz/anims/anm/player/ik/gear/PunchedCard.anm");
        pType.AddItemInHandsProfileIK("OZG_MarkTool", oneHanded, pBehavior, "dz/anims/anm/player/ik/gear/tuna.anm");
        pType.AddItemInHandsProfileIK("OZG_Board_Base", oneHanded, pBehavior, "OpenZone_Games/anims/grips/ozg_grip_board.anm");
        pType.AddItemInHandsProfileIK("OZG_DiceCan_Base", oneHanded, pBehavior, "dz/anims/anm/player/ik/gear/food_can.anm");
        pType.AddItemInHandsProfileIK("OZG_Piece_Base", oneHanded, pBehavior, "OpenZone_Games/anims/grips/ozg_grip_piece.anm");
        pType.AddItemInHandsProfileIK("OZG_Die_Base", oneHanded, pBehavior, "OpenZone_Games/anims/grips/ozg_grip_die.anm");
    }
}
