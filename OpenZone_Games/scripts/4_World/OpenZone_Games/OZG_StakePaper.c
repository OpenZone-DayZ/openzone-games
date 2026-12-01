// The paper of a game played for stakes (stakes-and-games design §3): when the
// game is folded or the deck gathered and somebody brought chips in, how much
// each player brought in all told and how much he had at the end. The mod's
// own paper (OZG_GamePaper, a Paper), its note's text set by the server: it is
// saved with the item, and reading it sends the text to the reader
// (OZG_ActionReadPaper).
//
// THE NOTE KEEPS 512 BYTES (MiscGameplayFunctions.SanitizeString cuts by bytes,
// so a cut can land inside a Ukrainian letter): the text is kept under 500.
class OZG_StakePaper
{
    static const int MOST_BYTES = 500;

    // The server writes the paper once for whoever reads it: its few words
    // stand in both languages.
    static string TitleOf(string gameId)
    {
        if (gameId == OZG_PokerConst.GAME_ID)
            return "Texas hold'em / Техаський холдем";
        if (gameId == OZG_OchkoConst.GAME_ID)
            return "Ochko / Очко";
        // The book of a place outlives a change of game: a paper made after
        // hold'em gave way to preferans was headed with preferans' bare id
        // (seen 2026-11-25).
        if (gameId == OZG_PrefConst.GAME_ID)
            return "Preferans / Преферанс";
        if (gameId == OZG_BridgeConst.GAME_ID)
            return "Bridge / Бридж";
        if (gameId == OZG_DurakConst.GAME_ID)
            return "Durak / Дурень";
        return gameId;
    }

    protected static string Two(int n)
    {
        if (n < 10)
            return "0" + n.ToString();
        return n.ToString();
    }

    // The text; names cut to `nameChars` characters when above 0.
    static string Text(OZG_SessionRec r, int nameChars, bool legend)
    {
        int year;
        int month;
        int day;
        int hour;
        int minute;
        GetGame().GetWorld().GetDate(year, month, day, hour, minute);
        string text = "OpenZone Games: " + TitleOf(r.GameId) + "\n";
        string when = Two(day) + "." + Two(month) + "." + year.ToString();
        when = when + " " + Two(hour) + ":" + Two(minute);
        text = text + when + "\n";
        if (legend)
            text = text + "in -> end / занесено -> наприкінці\n";
        for (int i = 0; i < r.StakeUids.Count(); i++)
        {
            int brought = r.StakeIn[i];
            int chips = r.StakeChips[i];
            if (brought <= 0 && chips <= 0)
                continue;
            string name = r.StakeNames[i];
            if (name == "")
                name = "?";
            if (nameChars > 0 && name.LengthUtf8() > nameChars)
                name = name.SubstringUtf8(0, nameChars);
            int diff = chips - brought;
            string sign = "";
            if (diff > 0)
                sign = "+";
            string line = name + ": " + brought.ToString() + " -> " + chips.ToString();
            line = line + " (" + sign + diff.ToString() + ")";
            text = text + line + "\n";
        }
        return text;
    }

    // A thing on the ground back onto the spot `at` when the engine set it
    // down aside (more than 5 cm off): there at the height it was given, then
    // onto the surface under it.
    protected static void PinTo(EntityAI thing, vector at)
    {
        vector landed = thing.GetPosition();
        float dx = landed[0] - at[0];
        float dz = landed[2] - at[2];
        float off = dx * dx + dz * dz;
        if (off <= 0.0025)
            return;
        vector spot = Vector(at[0], landed[1], at[2]);
        thing.SetPosition(spot);
        thing.PlaceOnSurface();
        vector now = thing.GetPosition();
        OZG_Log.Dbg("paper set aside by the engine to " + landed.ToString() + ", put back to " + now.ToString());
    }

    // Into the inventory of whoever folded or gathered, else onto the ground
    // where the deck lay. Nothing when nobody brought chips in.
    static void Make(OZG_SessionRec r, PlayerBase by, vector at)
    {
        if (!r || !r.StakeUids)
            return;
        bool any = false;
        for (int i = 0; i < r.StakeIn.Count(); i++)
        {
            if (r.StakeIn[i] > 0)
                any = true;
        }
        if (!any)
            return;
        string text = Text(r, 0, true);
        if (text.Length() > MOST_BYTES)
            text = Text(r, 12, true);
        if (text.Length() > MOST_BYTES)
            text = Text(r, 8, false);

        // The mod's own paper, the one paper that can be read (OZG_GamePaper).
        EntityAI made = null;
        if (by)
        {
            // Into a pocket, never the hands: a player's CreateInInventory
            // takes the hands when no pocket has room (humaninventory.c), and
            // a paper nobody asked to hold should not take them (until
            // 2026-12-01 the hands were also kept free for the deck, which now
            // stays on the ground).
            InventoryLocation pocket = new InventoryLocation();
            if (by.GetInventory().FindFirstFreeLocationForNewEntity("OZG_GamePaper", FindInventoryLocationType.CARGO | FindInventoryLocationType.ATTACHMENT, pocket))
                made = GameInventory.LocationCreateEntity(pocket, "OZG_GamePaper", ECE_IN_INVENTORY, RF_DEFAULT);
        }
        if (!made)
        {
            // Else on the spot where the deck lay (the owner, 2026-11-30: it
            // came down two or three metres aside). The engine sets a thing
            // made there aside when somebody stands close -- a paper made on a
            // place with nobody by lay exactly on it; one made with the
            // folder a metre off lay two metres further. So it goes back to
            // the spot, at the height it was given, and onto the surface
            // under it (as the game drops a construction's materials,
            // constructionbase.c).
            made = EntityAI.Cast(GetGame().CreateObjectEx("OZG_GamePaper", at, ECE_PLACE_ON_SURFACE));
            if (made)
                PinTo(made, at);
        }
        ItemBase paper = ItemBase.Cast(made);
        if (!paper)
        {
            OZG_Log.Warn("place " + r.PlaceId + ": the paper of the game was not made");
            return;
        }
        WrittenNoteData note = paper.GetWrittenNoteData();
        if (note)
            note.SetNoteText(text);
        string flat = text;
        flat.Replace("\n", " | ");
        OZG_Log.Info("place " + r.PlaceId + " paper: " + flat);
    }
}
