// The fan of cards in a player's hands, which everybody near sees.
//
// The server puts it into the hands of a present seated player who has cards
// and whose hands are empty (OZG_Session.Fans). It shows up to sixteen cards,
// as many as he holds, backs outwards. With RealCardsInHands on (the default,
// game in the world design §4) the server sends the cards he holds, in his
// window's order, each with its own back and face: whoever stands behind him
// can peek. With it off, the faces are a hand drawn by the fan's own number and
// sorted as hands are held -- the same on every client, so nobody learns
// anything -- in the back of the deck the game was laid out from.
//
// The places spread by the count (OZG_Turn): 12 degrees between neighbours
// while the fan fits in 120 degrees, past that 120 degrees shared out (the
// owner, 2026-12-01). Each client turns them itself from the count it has.
//
// It is never in the way: it can be dropped or swapped like any item, and
// whenever it leaves those hands, for any reason, it deletes itself a moment
// later. It comes back when the hands are empty again. Its class is of scope
// 1, so the world's storage never keeps one.
class OZG_Hand extends ItemBase
{
    static const int CARDS = 16;
    // A face's name: rank, then suit; the suits in the order a hand is sorted
    // in, so that the colours take turns.
    static const string RANKS = "23456789TJQKA";
    static const string SUITS = "shcd";

    // The fan's angles (the owner, 2026-12-01): 12 degrees between neighbours
    // while the fan fits in 120 degrees; past that, 120 degrees shared out.
    static const float SPREAD_STEP = 12.0;
    static const float SPREAD_MOST = 120.0;
    // Each place turns -90..+90 degrees about the pivot (model.cfg, slotN).
    static const float TURN_MOST = 90.0;

    // The faces the server sent (RealCardsInHands): three cards to a number,
    // ten bits a card -- the look times 64 plus the face (OZG_Cards.FaceCode).
    static const int FACE_NUMBERS = 6;
    static const int FACE_MOST = 1073741823;

    protected int m_OZG_Cards;
    protected int m_OZG_DeckNo;
    protected bool m_OZG_Real;
    protected int m_OZG_Face0;
    protected int m_OZG_Face1;
    protected int m_OZG_Face2;
    protected int m_OZG_Face3;
    protected int m_OZG_Face4;
    protected int m_OZG_Face5;

    // Client: what is drawn now.
    protected string m_OZG_ShownKey;

    void OZG_Hand()
    {
        m_OZG_DeckNo = -1;
        m_OZG_ShownKey = "";
        RegisterNetSyncVariableInt("m_OZG_Cards", 0, CARDS);
        RegisterNetSyncVariableInt("m_OZG_DeckNo", -1, 126);
        RegisterNetSyncVariableBool("m_OZG_Real");
        RegisterNetSyncVariableInt("m_OZG_Face0", 0, FACE_MOST);
        RegisterNetSyncVariableInt("m_OZG_Face1", 0, FACE_MOST);
        RegisterNetSyncVariableInt("m_OZG_Face2", 0, FACE_MOST);
        RegisterNetSyncVariableInt("m_OZG_Face3", 0, FACE_MOST);
        RegisterNetSyncVariableInt("m_OZG_Face4", 0, FACE_MOST);
        RegisterNetSyncVariableInt("m_OZG_Face5", 0, FACE_MOST);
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

    // Server: the faces the fan shows from its left, each with its look
    // (OZG_Game.FanCards); none (RealCardsInHands 0), and it draws its own.
    void OZG_SetFaces(array<string> cards, array<int> looks)
    {
        array<int> numbers = new array<int>();
        for (int n = 0; n < FACE_NUMBERS; n++)
            numbers.Insert(0);
        bool real = false;
        if (cards && cards.Count() > 0)
            real = true;
        int count = 0;
        if (real)
            count = cards.Count();
        if (count > CARDS)
            count = CARDS;
        for (int i = 0; i < count; i++)
        {
            int look = 0;
            if (looks && i < looks.Count())
                look = looks[i];
            if (look < 0 || look > 15)
                look = 0;
            int code = look * 64 + OZG_Cards.FaceCode(cards[i]);
            int at = i / 3;
            int place = i - at * 3;
            int weight = 1;
            if (place == 1)
                weight = 1024;
            if (place == 2)
                weight = 1048576;
            numbers[at] = numbers[at] + code * weight;
        }
        bool same = real == m_OZG_Real;
        if (same && numbers[0] != m_OZG_Face0)
            same = false;
        if (same && numbers[1] != m_OZG_Face1)
            same = false;
        if (same && numbers[2] != m_OZG_Face2)
            same = false;
        if (same && numbers[3] != m_OZG_Face3)
            same = false;
        if (same && numbers[4] != m_OZG_Face4)
            same = false;
        if (same && numbers[5] != m_OZG_Face5)
            same = false;
        if (same)
            return;
        m_OZG_Real = real;
        m_OZG_Face0 = numbers[0];
        m_OZG_Face1 = numbers[1];
        m_OZG_Face2 = numbers[2];
        m_OZG_Face3 = numbers[3];
        m_OZG_Face4 = numbers[4];
        m_OZG_Face5 = numbers[5];
        SetSynchDirty();
    }

    // Both sides: card i's ten bits.
    protected int OZG_CodeAt(int i)
    {
        int at = i / 3;
        int place = i - at * 3;
        int number = m_OZG_Face0;
        if (at == 1)
            number = m_OZG_Face1;
        if (at == 2)
            number = m_OZG_Face2;
        if (at == 3)
            number = m_OZG_Face3;
        if (at == 4)
            number = m_OZG_Face4;
        if (at == 5)
            number = m_OZG_Face5;
        if (place == 1)
            number = number / 1024;
        if (place == 2)
            number = number / 1048576;
        return number % 1024;
    }

    // The stand's look at what the fan carries: "n=13 real=1 As/0 Kh/1 ...".
    string OZG_Describe()
    {
        string countText = m_OZG_Cards.ToString();
        string text = "n=" + countText;
        if (m_OZG_Real)
            text = text + " real=1";
        else
            text = text + " real=0";
        if (!m_OZG_Real)
            return text;
        for (int i = 0; i < m_OZG_Cards; i++)
        {
            int code = OZG_CodeAt(i);
            int look = code / 64;
            string lookText = look.ToString();
            string face = OZG_Cards.FaceOfCode(code % 64);
            text = text + " " + face + "/" + lookText;
        }
        return text;
    }

    // The angle between neighbours for a fan of `cards`.
    static float StepFor(int cards)
    {
        if (cards < 2)
            return 0.0;
        float wide = SPREAD_STEP * (cards - 1);
        if (wide <= SPREAD_MOST)
            return SPREAD_STEP;
        return SPREAD_MOST / (cards - 1);
    }

    // The first place a hand of `cards` fills: the hand takes the last places,
    // the nearest the holder, so that a short hand lies against the thumb and
    // well clear of the index finger behind the fan (hand.py, BACK_DEPTH).
    static int FirstPlace(int cards)
    {
        if (cards >= CARDS)
            return 0;
        if (cards < 0)
            cards = 0;
        return CARDS - cards;
    }

    // Client: the places in use turned to their angles, centred on the pivot;
    // the others stand up, hidden.
    protected void OZG_Turn(int cards)
    {
        float step = StepFor(cards);
        float middle = (cards - 1) * 0.5;
        int first = FirstPlace(cards);
        for (int i = 0; i < CARDS; i++)
        {
            float angle = 0.0;
            int k = i - first;
            if (k >= 0 && k < cards)
                angle = (k - middle) * step;
            float phase = (angle + TURN_MOST) / (2.0 * TURN_MOST);
            int number = i + 1;
            string source = "slot" + number.ToString();
            SetAnimationPhase(source, phase);
        }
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

    // The places the player's cards do not fill are blanked; the last N
    // places show his cards from his left, turned about the pivot.
    protected void OZG_Show()
    {
        if (GetGame().IsDedicatedServer())
            return;
        // Until the server has said how many, the fan is as its config made
        // it.
        if (m_OZG_Cards <= 0)
            return;
        string key = OZG_ShownKey();
        if (key == m_OZG_ShownKey)
            return;
        m_OZG_ShownKey = key;

        string deckClass = OZG_Decks.ClassOf(m_OZG_DeckNo);
        string sheet = OZG_Decks.SheetOf(deckClass);
        int deckLook = OZG_Decks.LookOfDeck(deckClass);
        array<string> faces = new array<string>();
        OZG_Faces(faces);
        TStringArray own = GetHiddenSelectionsTextures();
        TStringArray mats = GetHiddenSelectionsMaterials();
        int first = FirstPlace(m_OZG_Cards);
        int shown = 0;
        for (int i = 0; i < CARDS; i++)
        {
            int number = i + 1;
            string numberText = number.ToString();
            int at = GetHiddenSelectionIndex("card" + numberText);
            int faceAt = GetHiddenSelectionIndex("face" + numberText);
            if (at < 0)
                continue;
            // k: which of his cards this place shows, from his left.
            int k = i - first;
            bool on = k >= 0 && k < m_OZG_Cards;
            // Shown or hidden through the config's simpleHiddenSelections (card1..16,
            // then face1..16): an empty texture hid a back, but a face so emptied drew
            // the model's own picture (seen on the stand, 2026-11-30).
            SetSimpleHiddenSelectionState(i, on);
            SetSimpleHiddenSelectionState(CARDS + i, on);
            if (!on)
                continue;
            int look = deckLook;
            string face = faces[k];
            string back = sheet;
            if (m_OZG_Real)
            {
                int code = OZG_CodeAt(k);
                look = code / 64;
                face = OZG_Cards.FaceOfCode(code % 64);
                string lookSheet = OZG_Decks.SheetAt(look);
                if (lookSheet != "")
                    back = lookSheet;
            }
            if (back == "" && own && at < own.Count())
                back = own[at];
            SetObjectTexture(at, back);
            if (mats && at < mats.Count())
                SetObjectMaterial(at, mats[at]);
            if (faceAt >= 0)
            {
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
        OZG_Turn(m_OZG_Cards);
        string shownText = shown.ToString();
        string countText = m_OZG_Cards.ToString();
        string kind = "own";
        if (m_OZG_Real)
            kind = "real";
        OZG_Log.Dbg("fan: " + shownText + " of " + countText + " cards shown, " + kind + " faces, sheet '" + sheet + "'");
    }

    // What the fan draws, as one text: a change of any of it is a repaint.
    protected string OZG_ShownKey()
    {
        string key = m_OZG_Cards.ToString();
        string deckText = m_OZG_DeckNo.ToString();
        key = key + "|" + deckText;
        if (m_OZG_Real)
            key = key + "|r";
        string f0 = m_OZG_Face0.ToString();
        key = key + "|" + f0;
        string f1 = m_OZG_Face1.ToString();
        key = key + "|" + f1;
        string f2 = m_OZG_Face2.ToString();
        key = key + "|" + f2;
        string f3 = m_OZG_Face3.ToString();
        key = key + "|" + f3;
        string f4 = m_OZG_Face4.ToString();
        key = key + "|" + f4;
        string f5 = m_OZG_Face5.ToString();
        key = key + "|" + f5;
        return key;
    }

    // The faces the fan shows with no real cards, one a card from its left:
    // CARDS cards of the fifty-two, drawn by the fan's network number (the same
    // on every client) and sorted by suit, then rank.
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
// the thumb and the index finger by its middle, a chess piece or a disc stands
// in the same pinch as the game's thermometer stands, its base under the
// fingers and its front to the eyes while the hand is raised (the stalker
// figurines, whose front is the model's -Z, by a grip turned half round). The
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
        pType.AddItemInHandsProfileIK("OZG_Deck_Base", "OpenZone_Games/anims/ozg_deck.asi", pBehavior, "dz/anims/anm/player/ik/gear/Matchbox.anm");
        pType.AddItemInHandsProfileIK("OZG_Card_Base", "OpenZone_Games/anims/ozg_card.asi", pBehavior, "dz/anims/anm/player/ik/gear/PunchedCard.anm");
        pType.AddItemInHandsProfileIK("OZG_MarkTool", oneHanded, pBehavior, "dz/anims/anm/player/ik/gear/tuna.anm");
        pType.AddItemInHandsProfileIK("OZG_Board_Base", oneHanded, pBehavior, "OpenZone_Games/anims/grips/ozg_grip_board.anm");
        pType.AddItemInHandsProfileIK("OZG_DiceCan_Base", oneHanded, pBehavior, "dz/anims/anm/player/ik/gear/food_can.anm");
        pType.AddItemInHandsProfileIK("OZG_Piece_Base", oneHanded, pBehavior, "OpenZone_Games/anims/grips/ozg_grip_piece.anm");
        pType.AddItemInHandsProfileIK("OZG_Die_Base", "OpenZone_Games/anims/ozg_die.asi", pBehavior, "OpenZone_Games/anims/grips/ozg_grip_die.anm");
        string figure = "OpenZone_Games/anims/grips/ozg_grip_figure.anm";
        string sides = "wb";
        string kinds = "KQRBNP";
        for (int s = 0; s < 2; s++)
        {
            for (int k = 0; k < 6; k++)
            {
                string figureClass = "OZG_Chess_Stalker_" + sides.Substring(s, 1) + kinds.Substring(k, 1);
                pType.AddItemInHandsProfileIK(figureClass, oneHanded, pBehavior, figure);
            }
        }
    }
}
