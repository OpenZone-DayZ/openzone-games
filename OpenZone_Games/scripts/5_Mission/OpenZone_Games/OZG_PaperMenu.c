// The paper of a game played for stakes, read (OZG_GamePaper's "Read"): a sheet
// over the dimmed screen with its text typed on it, and a button that puts it
// away (Esc too). The server sends the text (OZG_Const.OP_PAPER); the window
// only shows it. ozg_paper.layout, a line of text ozg_paper_line.layout; the
// sizes below are of a screen 1080 high and grow or shrink with the screen.
class OZG_PaperMenu : UIScriptedMenu
{
    protected static string s_Next;
    protected static ref array<string> s_Reslashed;

    protected static const string LAYOUT_ROOT = "OpenZone_Games/gui/layouts/ozg_game.layout";
    protected static const string LAYOUT = "OpenZone_Games/gui/layouts/ozg_paper.layout";
    protected static const string LAYOUT_LINE = "OpenZone_Games/gui/layouts/ozg_paper_line.layout";
    protected static const string LAYOUT_BTN = "OpenZone_Games/gui/layouts/ozg_gbtn_classic.layout";
    // The sheet grows to its longest line, between these widths (the widest
    // keeps "OpenZone Games: Texas hold'em / Техаський холдем" on one line).
    protected static const float SHEET_LEAST = 520;
    protected static const float SHEET_MOST = 880;
    protected static const float PAD = 36;
    // The typewriter face's line (its whole cell, 30 pixels in its atlas),
    // and its letter: every letter as wide, 16 of the cell's 30 (measured on
    // the stand 2026-11-30, Latin and Cyrillic alike). A line is set a line
    // apart. A MultilineTextWidget would draw the face at its own 30 pixels
    // on every screen (dayz-modding gui-layouts, "Wrapped text"), so the
    // window wraps the text itself, a TextWidget a line.
    protected static const float LINE = 30;
    protected static const float LETTER = 16;
    // Lines after these many are not set (a paper holds 500 bytes).
    protected static const int ROWS_MOST = 40;
    protected static const float BTN_W = 170;
    protected static const float BTN_H = 38;
    protected static const float BTN_TEXT = 15;

    protected Widget m_Paper;
    protected Widget m_Sheet;
    protected ref array<TextWidget> m_Lines;
    protected Widget m_Close;
    protected string m_Shown;
    protected bool m_Claimed;

    void OZG_PaperMenu()
    {
        if (!s_Reslashed)
            s_Reslashed = new array<string>();
        m_Lines = new array<TextWidget>();
    }

    // The server's answer to "Read" (OZG_MissionGameplay.OZG_SvcRes): the window
    // opens on its text, never over a player who is not there to read it, nor
    // after the paper has come down again (OZG_ActionReadPaper).
    static void Answer(string text)
    {
        PlayerBase player = PlayerBase.Cast(GetGame().GetPlayer());
        if (!player || !player.IsAlive() || player.IsUnconscious())
            return;
        ActionManagerBase actions = player.GetActionManager();
        if (!actions || !OZG_ActionReadPaper.Cast(actions.GetRunningAction()))
            return;
        s_Next = text;
        GetGame().GetUIManager().EnterScriptedMenu(OZG_Const.MENU_PAPER, null);
    }

    // A layout's widgets, checked by the root's name (OZG_KitMenu.MakeLayout: the
    // engine can hand back a layout made earlier for another path).
    protected static Widget MakeLayout(string path, Widget parent, string root)
    {
        string asked = path;
        if (s_Reslashed.Find(path) >= 0)
            asked.Replace("/", "\\");
        Widget w = GetGame().GetWorkspace().CreateWidgets(asked, parent);
        if (w && w.GetName() != root && asked == path)
        {
            w.Unlink();
            s_Reslashed.Insert(path);
            asked.Replace("/", "\\");
            w = GetGame().GetWorkspace().CreateWidgets(asked, parent);
        }
        if (!w)
            OZG_Log.Error("the paper's window could not load " + path);
        return w;
    }

    // The windows' own dimmed root (as the kit's window), the sheet on it.
    override Widget Init()
    {
        layoutRoot = GetGame().GetWorkspace().CreateWidgets(LAYOUT_ROOT);
        if (!layoutRoot)
            return null;
        m_Paper = MakeLayout(LAYOUT, layoutRoot, "OZG_PaperRoot");
        if (!m_Paper)
            return layoutRoot;
        m_Sheet = m_Paper.FindAnyWidget("OZG_PaperSheet");
        m_Close = MakeLayout(LAYOUT_BTN, m_Paper, "OZG_GenBtnClassic");
        return layoutRoot;
    }

    override void OnShow()
    {
        super.OnShow();
        if (!layoutRoot || !m_Paper || !m_Sheet || !m_Close)
        {
            Close();
            return;
        }
        m_Claimed = true;
        Mission mission = GetGame().GetMission();
        if (mission)
        {
            mission.AddActiveInputExcludes(ShutOut());
            Hud hud = mission.GetHud();
            if (hud)
            {
                hud.ShowHudUI(false);
                hud.ShowQuickbarUI(false);
            }
        }
        m_Shown = s_Next;
        s_Next = "";
        Lay();
        OZG_Sounds.PlayLocal("click", null);
    }

    override void OnHide()
    {
        if (m_Claimed)
        {
            m_Claimed = false;
            Mission mission = GetGame().GetMission();
            if (mission)
            {
                mission.RemoveActiveInputExcludes(ShutOut(), true);
                Hud hud = mission.GetHud();
                if (hud)
                {
                    hud.ShowHudUI(true);
                    hud.ShowQuickbarUI(true);
                }
            }
        }
        super.OnHide();
    }

    // What the window shuts out (as the kit's): voice stays.
    protected static array<string> ShutOut()
    {
        array<string> groups = new array<string>();
        groups.Insert("inventory");
        groups.Insert("hotkey");
        groups.Insert("movement");
        groups.Insert("UAGear");
        return groups;
    }

    // The sheet as wide as its longest line (within its bounds) and as tall as
    // its lines once the long ones wrap, in the middle of the screen; the
    // button at its foot on the right. Every line is on the sheet: a paper
    // holds 500 bytes at most (OZG_StakePaper), some fourteen lines.
    protected void Lay()
    {
        int sw;
        int sh;
        GetScreenSize(sw, sh);
        float k = sh / 1080.0;
        array<string> lines = new array<string>();
        m_Shown.Split("\n", lines);
        int longest = 0;
        int i;
        for (i = 0; i < lines.Count(); i++)
        {
            int n = lines[i].LengthUtf8();
            if (n > longest)
                longest = n;
        }
        float units = longest * LETTER + 2 * PAD;
        if (units < SHEET_LEAST)
            units = SHEET_LEAST;
        if (units > SHEET_MOST)
            units = SHEET_MOST;
        int perLine = Math.Floor((units - 2 * PAD) / LETTER);
        if (perLine < 1)
            perLine = 1;
        array<string> rows = new array<string>();
        for (i = 0; i < lines.Count() && rows.Count() < ROWS_MOST; i++)
            Wrap(lines[i], perLine, rows);
        if (rows.Count() == 0)
            rows.Insert("");
        float w = units * k;
        float pitch = LINE * k;
        float textH = rows.Count() * pitch;
        float h = PAD * 2 * k + textH + (BTN_H + 14) * k;
        float x = (sw - w) * 0.5;
        float y = (sh - h) * 0.5;
        m_Sheet.SetPos(x, y);
        m_Sheet.SetSize(w, h);
        float pad = PAD * k;
        int size = Math.Round(LINE * k);
        for (i = 0; i < rows.Count(); i++)
        {
            TextWidget line = LineWidget(i);
            if (!line)
                break;
            float rowY = y + pad + i * pitch;
            line.SetPos(x + pad, rowY);
            line.SetSize(w - 2 * pad, pitch);
            line.SetTextExactSize(size);
            line.SetText(rows[i]);
            line.Show(true);
        }
        for (i = rows.Count(); i < m_Lines.Count(); i++)
            m_Lines[i].Show(false);
        float bw = BTN_W * k;
        float bh = BTN_H * k;
        m_Close.SetPos(x + w - pad - bw, y + h - pad * 0.6 - bh);
        m_Close.SetSize(bw, bh);
        TextWidget label = TextWidget.Cast(m_Close.FindAnyWidget("OZG_GenBtnClassicText"));
        if (label)
        {
            int labelSize = Math.Round(BTN_TEXT * k);
            label.SetTextExactSize(labelSize);
            label.SetText(Widget.TranslateString("#STR_OZG_PAPER_CLOSE"));
        }
    }

    // A line of the paper in rows of at most `perLine` letters, broken at the
    // last space that leaves a row more than half full, else where it must;
    // the space it broke at starts no row.
    protected static void Wrap(string text, int perLine, array<string> rows)
    {
        string rest = text;
        int guard = 0;
        while (rest.LengthUtf8() > perLine && guard < ROWS_MOST)
        {
            guard++;
            int cut = perLine;
            int half = perLine / 2;
            for (int c = perLine; c > half; c--)
            {
                string at = rest.SubstringUtf8(c, 1);
                if (at == " ")
                {
                    cut = c;
                    break;
                }
            }
            string head = rest.SubstringUtf8(0, cut);
            rows.Insert(head);
            int left = rest.LengthUtf8() - cut;
            string tail = rest.SubstringUtf8(cut, left);
            while (tail.LengthUtf8() > 0)
            {
                string first = tail.SubstringUtf8(0, 1);
                if (first != " ")
                    break;
                int more = tail.LengthUtf8() - 1;
                tail = tail.SubstringUtf8(1, more);
            }
            rest = tail;
        }
        rows.Insert(rest);
    }

    // The widget of row `i`, made when it is first wanted.
    protected TextWidget LineWidget(int i)
    {
        while (m_Lines.Count() <= i)
        {
            Widget made = MakeLayout(LAYOUT_LINE, m_Paper, "OZG_PaperLine");
            TextWidget line = TextWidget.Cast(made);
            if (!line)
                return null;
            m_Lines.Insert(line);
        }
        return m_Lines[i];
    }

    override void Update(float timeslice)
    {
        super.Update(timeslice);
        if (!layoutRoot)
            return;
        if (GetUApi().GetInputByID(UAUIBack).LocalPress())
        {
            Close();
            return;
        }
        PlayerBase player = PlayerBase.Cast(GetGame().GetPlayer());
        if (!player || !player.IsAlive() || player.IsUnconscious())
            Close();
    }

    override bool OnClick(Widget w, int x, int y, int button)
    {
        if (w && w == m_Close)
        {
            Close();
            return true;
        }
        return super.OnClick(w, x, y, button);
    }

    // The button lights its edge under the mouse, as the game window's do.
    override bool OnMouseEnter(Widget w, int x, int y)
    {
        if (w && w == m_Close)
            ShowEdge(true);
        return super.OnMouseEnter(w, x, y);
    }

    override bool OnMouseLeave(Widget w, Widget enterW, int x, int y)
    {
        if (w && w == m_Close)
            ShowEdge(false);
        return super.OnMouseLeave(w, enterW, x, y);
    }

    protected void ShowEdge(bool on)
    {
        Widget edge = m_Close.FindAnyWidget("OZG_GenBtnClassicEdge");
        if (edge)
            edge.Show(on);
    }
}
