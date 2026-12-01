// The game in the world, drawn (game in the world design §5.3): every client
// draws the line of each place near its camera -- the pieces on a board, the
// dice of the last throws, the cards on the mat -- as local objects of the
// prop classes (OZG_Prop). The server knows none of them.

// One of the things drawn. It exists on one client only and is nothing a
// cursor or a body should meet: the action cursor's ray skips a hit that
// cannot be an action target and takes the next one (actiontargets.c:267), so
// the place under it keeps its actions.
class OZG_Prop extends ItemBase
{
    override void SetActions()
    {
    }

    override bool IsInventoryVisible()
    {
        return false;
    }

    override bool DisableVicinityIcon()
    {
        return true;
    }

    override bool IsTakeable()
    {
        return false;
    }

    override bool CanPutInCargo(EntityAI parent)
    {
        return false;
    }

    override bool CanPutIntoHands(EntityAI parent)
    {
        return false;
    }

    override bool CanBeActionTarget()
    {
        return false;
    }
}

// A thing to draw, in the place's frame: the item it stands for (its model,
// its pictures), where it is, how its model's axes lie, its size, and for a
// card the pictures of its face and back.
class OZG_ShowThing
{
    string Item;
    vector Pos;
    vector AX;
    vector AY;
    vector AZ;
    float Scale;
    string Face;
    string Back;

    void OZG_ShowThing()
    {
        Scale = 1.0;
        AX = Vector(1, 0, 0);
        AY = Vector(0, 1, 0);
        AZ = Vector(0, 0, 1);
    }

    static OZG_ShowThing Of(string item, vector pos, float yawDeg)
    {
        OZG_ShowThing t = new OZG_ShowThing();
        t.Item = item;
        t.Pos = pos;
        t.Turn(yawDeg);
        return t;
    }

    // Turned about the place's up, clockwise seen from above, the model's
    // axes as they stand now.
    void Turn(float yawDeg)
    {
        float r = yawDeg * Math.DEG2RAD;
        float c = Math.Cos(r);
        float s = Math.Sin(r);
        AX = Spin(AX, c, s);
        AY = Spin(AY, c, s);
        AZ = Spin(AZ, c, s);
    }

    protected static vector Spin(vector v, float c, float s)
    {
        float x = v[0] * c + v[2] * s;
        float z = v[2] * c - v[0] * s;
        return Vector(x, v[1], z);
    }
}

// What one place shows on this client.
class OZG_PlaceShow
{
    string Key;
    ref array<Object> Made;
    // The place drawn on: its deck block is hidden while a pile lies there.
    OZG_Place Place;

    void OZG_PlaceShow()
    {
        Made = new array<Object>();
    }

    void Clear()
    {
        for (int i = 0; i < Made.Count(); i++)
        {
            if (Made[i])
                GetGame().ObjectDelete(Made[i]);
        }
        Made.Clear();
        Key = "";
        if (Place)
            Place.OZG_HideDeck(false);
    }

    void Draw(OZG_Place place, string key)
    {
        Clear();
        Key = key;
        int kind = place.OZG_WorldKind();
        array<int> words = new array<int>();
        place.OZG_WorldWords(words);
        OZG_WorldLine line = new OZG_WorldLine();
        line.Read(words);
        array<ref OZG_ShowThing> things = new array<ref OZG_ShowThing>();
        OZG_ShowBoards.Lay(kind, line, things);
        OZG_ShowCards.Lay(kind, line, things);
        Place = place;
        OZG_WorldLine again = new OZG_WorldLine();
        again.Read(words);
        place.OZG_HideDeck(OZG_ShowCards.HidesDeck(kind, again));
        vector pm[4];
        place.GetTransform(pm);
        for (int i = 0; i < things.Count(); i++)
            Make(things[i], pm);
        string madeText = Made.Count().ToString();
        string kindText = kind.ToString();
        vector o = place.GetOrientation();
        float yawF = o[0];
        int yaw = Math.Round(yawF);
        string yawText = yaw.ToString();
        string drawn = "world: place " + place.OZG_Id() + " drawn, " + madeText + " things, kind " + kindText;
        OZG_Log.Dbg(drawn + ", yaw " + yawText);
    }

    protected void Make(OZG_ShowThing t, vector pm[4])
    {
        string cls = OZG_WorldShow.ShowClassOf(t.Item);
        if (cls == "")
            return;
        vector at = pm[3] + pm[0] * t.Pos[0] + pm[1] * t.Pos[1] + pm[2] * t.Pos[2];
        Object o = GetGame().CreateObjectEx(cls, at, ECE_LOCAL);
        if (!o)
            return;
        vector m4[4];
        m4[0] = pm[0] * t.AX[0] + pm[1] * t.AX[1] + pm[2] * t.AX[2];
        m4[1] = pm[0] * t.AY[0] + pm[1] * t.AY[1] + pm[2] * t.AY[2];
        m4[2] = pm[0] * t.AZ[0] + pm[1] * t.AZ[1] + pm[2] * t.AZ[2];
        m4[3] = at;
        o.SetTransform(m4);
        if (t.Scale != 1.0)
            o.SetScale(t.Scale);
        OZG_WorldShow.Paint(o, t);
        Made.Insert(o);
    }
}

// Every place this client draws, ticked from the mission.
class OZG_WorldShow
{
    // Drawn within NEAR metres of the camera, cleared beyond FAR.
    static const float NEAR = 20.0;
    static const float FAR = 25.0;
    static const float EVERY = 0.5;

    protected static ref map<string, ref OZG_PlaceShow> s_Shown = new map<string, ref OZG_PlaceShow>();
    protected static ref map<string, ref TStringArray> s_Textures = new map<string, ref TStringArray>();
    protected static ref map<string, ref TStringArray> s_Materials = new map<string, ref TStringArray>();
    protected static float s_Wait;

    static void Tick(float dt)
    {
        if (!GetGame() || GetGame().IsDedicatedServer())
            return;
        s_Wait = s_Wait - dt;
        if (s_Wait > 0)
            return;
        s_Wait = EVERY;
        vector eye = GetGame().GetCurrentCameraPosition();
        array<OZG_Place> all = OZG_Place.All();
        array<string> seen = new array<string>();
        for (int i = 0; i < all.Count(); i++)
        {
            OZG_Place place = all[i];
            if (!place)
                continue;
            string id = place.OZG_Id();
            if (id == "")
                continue;
            seen.Insert(id);
            OZG_PlaceShow shown;
            s_Shown.Find(id, shown);
            float dist = vector.Distance(eye, place.GetPosition());
            bool hasLine = false;
            if (place.OZG_WorldKind() != OZG_WorldKind.NONE)
                hasLine = true;
            bool wanted = false;
            if (hasLine && dist <= NEAR)
                wanted = true;
            if (shown && shown.Key != "" && hasLine && dist <= FAR)
                wanted = true;
            if (!wanted)
            {
                if (shown)
                {
                    shown.Clear();
                    s_Shown.Remove(id);
                    OZG_Log.Dbg("world: place " + id + " cleared");
                }
                continue;
            }
            string key = KeyOf(place);
            if (shown && shown.Key == key)
                continue;
            if (!shown)
            {
                shown = new OZG_PlaceShow();
                s_Shown.Set(id, shown);
            }
            shown.Draw(place, key);
        }
        // A place gone from this client's world without a word.
        array<string> gone = new array<string>();
        for (int k = 0; k < s_Shown.Count(); k++)
        {
            string shownId = s_Shown.GetKey(k);
            if (seen.Find(shownId) < 0)
                gone.Insert(shownId);
        }
        for (int g = 0; g < gone.Count(); g++)
            Forget(gone[g]);
    }

    // The place left this client's world (OZG_Place.EEDelete).
    static void Gone(OZG_Place place)
    {
        if (!GetGame() || GetGame().IsDedicatedServer() || !place)
            return;
        Forget(place.OZG_Id());
    }

    protected static void Forget(string id)
    {
        OZG_PlaceShow shown;
        if (!s_Shown.Find(id, shown))
            return;
        if (shown)
            shown.Clear();
        s_Shown.Remove(id);
    }

    // The line and where the place lies: either changing is a new drawing.
    protected static string KeyOf(OZG_Place place)
    {
        vector p = place.GetPosition();
        vector o = place.GetOrientation();
        string where = p.ToString();
        string turn = o.ToString();
        return place.OZG_WorldKey() + "@" + where + "/" + turn;
    }

    // "OZG_Prop_" and the name of the item's model file.
    static string ShowClassOf(string item)
    {
        if (item == "")
            return "";
        string model = GetGame().ConfigGetTextOut("CfgVehicles " + item + " model");
        model.Replace("/", "\\");
        int cut = model.LastIndexOf("\\");
        string file = model;
        if (cut >= 0)
            file = model.Substring(cut + 1, model.Length() - cut - 1);
        int dot = file.LastIndexOf(".");
        if (dot > 0)
            file = file.Substring(0, dot);
        file.ToLower();
        if (file == "")
            return "";
        return "OZG_Prop_" + file;
    }

    // The pictures of the item a thing stands for, or a card's own.
    static void Paint(Object thing, OZG_ShowThing t)
    {
        EntityAI o = EntityAI.Cast(thing);
        if (!o)
            return;
        if (t.Face != "" || t.Back != "")
        {
            string material = "OpenZone_Games\\data\\cards\\ozg_card.rvmat";
            if (t.Face != "")
            {
                o.SetObjectTexture(0, t.Face);
                o.SetObjectMaterial(0, material);
            }
            if (t.Back != "")
            {
                o.SetObjectTexture(1, t.Back);
                o.SetObjectMaterial(1, material);
            }
            return;
        }
        TStringArray textures = TexturesOf(t.Item);
        TStringArray materials = MaterialsOf(t.Item);
        for (int i = 0; i < textures.Count(); i++)
            o.SetObjectTexture(i, textures[i]);
        for (int m = 0; m < materials.Count(); m++)
            o.SetObjectMaterial(m, materials[m]);
    }

    protected static TStringArray TexturesOf(string item)
    {
        TStringArray found;
        if (s_Textures.Find(item, found))
            return found;
        found = new TStringArray();
        GetGame().ConfigGetTextArray("CfgVehicles " + item + " hiddenSelectionsTextures", found);
        s_Textures.Set(item, found);
        return found;
    }

    protected static TStringArray MaterialsOf(string item)
    {
        TStringArray found;
        if (s_Materials.Find(item, found))
            return found;
        found = new TStringArray();
        GetGame().ConfigGetTextArray("CfgVehicles " + item + " hiddenSelectionsMaterials", found);
        s_Materials.Set(item, found);
        return found;
    }
}
