// ILION designs: the pages of the new designs as a grid of equal blocks. While a page is open every control of the
// code that already draws it takes the next block of the grid (its name above, the control across the block), and the
// loose texts around the controls are not shown. The controls, their ids and what they change stay the same.
// Included by ilion_theme.h, inside its namespace.
namespace Tiles
{
// A tall panel with a title: small controls go in it as rows instead of having a block each
struct Panel
{
    std::string title;
    int count = 0, now = 0; // rows of the last frame and of this one
    ImRect rect;            // the room of its rows
};

struct Page
{
    bool on = false;
    bool inside = false; // drawing the control of a block: it draws itself as always
    ImGuiWindow* window = nullptr;
    ImVec2 min, max;     // the grid, in pixels
    float u = 1.0f;      // pixels of a design unit
    float gap = 16.0f;
    int columns = 0;     // 0: by the number of blocks
    bool byColumn = false;
    int index = 0, count = 0;
    bool open = false;   // the folded sections of the source are read as open
    std::vector<std::string> only, never;
    std::string name;    // the name of the next block, when the control has none
    std::map<std::string, std::string> alias; // short names of the blocks, by the key of their control
    int limit = 0;          // 0: every control; n: only the first n have a block
    int from = 0;           // the first ones that have none here (they are in another box)
    int asked = 0;          // the controls there are, with a block or not
    bool wideFirst = false; // the first block takes a whole row
    std::string forced;  // the name of the next block shown, whatever its control says
    std::string group;   // small caption over the name
    std::vector<Panel> panels;        // none: blocks
    int panel = 0;                    // where the next rows go
    std::map<std::string, int> panelOf; // the panel of a control by its key, over the one in turn
    std::vector<int> byOrder;         // or by its place in the source; -1: not shown
    bool lit = false;                 // the next button is one that is on
    bool framed = false;              // the Industrial look: a thin frame with its name in a strip, the control under it
    float reserve = 0.0f;             // room for a small key at the right of the next row (see Corner)
    bool compact = false;             // panels of their own widths: a narrow one has a small switch at the right of each row
    bool toggle = false;              // the next control is one of those switches
    bool tinted = false;              // the next combo shows its value in this colour
    ImVec4 tint;
    bool piloted = false;             // the next block has this pilot in its corner
    std::string corner;               // the next block has this small key at the right of its name (see Corner)
    ImRect cornerRect;
    ImVec4 pilot;
    ImVec4 chosen = PilotOn;          // the pilot of a choice that isn't off
    ImFont* text = nullptr;
    ImFont* bold = nullptr;
    bool sheet = false;               // one framed box whose rows go side by side in columns (see Grid)
    ImRect clip;                      // what is seen of the page
    bool probe = false;               // the blocks are counted and none is seen
    bool explain = false;             // a row with room says under its name what it does (the tooltip of its control)
    std::string last;                 // the row an explanation belongs to
    std::vector<std::pair<ImVec4, std::string>> notes; // what the source warns of now, at the foot of a sheet
    bool warningsOnly = false;        // its plain remarks stay out of that foot
};
inline Page page;

// The explanations of the rows, by their name: each is known once its control was drawn
inline std::string tipPage; // the page they belong to, where two pages give one name to different things (white style)
inline std::map<std::string, std::string>& Tips()
{
    static std::map<std::string, std::map<std::string, std::string>> tips;
    return tips[tipPage];
}
inline void Explain(const char* tip)
{
    if (!page.on || !page.explain || page.last.empty() || tip == nullptr)
        return;
    std::string text(tip);
    if (const size_t end = text.find("\n\n"); end != std::string::npos)
        text.resize(end);
    for (size_t i = 0; i < text.size(); i++)
        if (text[i] == '\n')
        {
            text[i] = ' ';
            // Two sentences on two lines, without their stop
            if (!tipPage.empty() && i > 0 && isalnum((unsigned char) text[i - 1]) && i + 1 < text.size() && ((unsigned char) text[i + 1] >= 0x80 || isupper((unsigned char) text[i + 1])))
                text.insert(i++, ".");
        }
    Tips()[page.last] = text;
    page.last.clear();
}
inline void Note(const ImVec4& colour, const char* text)
{
    const ImVec4 dim = ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled);
    if (page.warningsOnly && colour.x == dim.x && colour.y == dim.y && colour.z == dim.z)
        return;
    if (page.on && page.sheet && text != nullptr && text[0] != 0)
        page.notes.emplace_back(colour, text);
}
// As much of a text as fits in some lines: whole sentences when one fits, else cut with dots
inline std::string FitLines(ImFont* font, float size, float width, float height, std::string text)
{
    const auto fits = [&](const std::string& s) { return font->CalcTextSizeA(size, FLT_MAX, width, s.c_str()).y <= height + 1.0f; };
    if (fits(text))
        return text;
    if (height < size)
        return {};
    std::string cut = text;
    while (true)
    {
        const size_t dot = cut.find_last_of(".;", cut.size() >= 2 ? cut.size() - 2 : 0);
        if (dot == std::string::npos || dot < 12)
            break;
        const bool decimal = cut[dot] == '.' && cut[dot + 1] >= '0' && cut[dot + 1] <= '9'; // 0.5 doesn't end a sentence
        cut.resize(dot + (decimal ? 0 : 1));
        if (!decimal && fits(cut))
        {
            if (cut.back() == ';')
                cut.back() = '.';
            return cut;
        }
    }
    while (!text.empty() && !fits(text + "..."))
    {
        const size_t space = text.find_last_of(' ');
        if (space == std::string::npos)
            return {};
        text.resize(space);
    }
    return text + "...";
}

inline bool sheetNext = false, explainNext = false; // the next page is a sheet; its rows say what they do
inline std::vector<float> weights; // widths of the panels of the next page; empty: equal

inline void Lamp(ImDrawList* draw, ImVec2 centre, float radius, const ImVec4& colour)
{
    ImVec4 halo = colour;
    halo.w = 0.22f;
    draw->AddCircleFilled(centre, radius * 1.8f, ImGui::GetColorU32(halo));
    draw->AddCircleFilled(centre, radius, ImGui::GetColorU32(colour));
}
inline void Pilot(const ImVec4& colour)
{
    page.piloted = page.on;
    page.pilot = colour;
}

inline bool On() { return page.on && !page.inside && ImGui::GetCurrentWindow() == page.window; }
inline void Name(const char* name)
{
    if (page.on)
        page.name.assign(name, ImGui::FindRenderedTextEnd(name));
}

// The English id of a control: what follows ### in a translated label
inline const char* Key(const char* label)
{
    const char* id = std::strstr(label, "###");
    return id != nullptr ? id + 3 : label;
}

inline bool Wanted(const char* label)
{
    const std::string key = Key(label);
    if (std::find(page.never.begin(), page.never.end(), key) != page.never.end())
        return false;
    return page.only.empty() || std::find(page.only.begin(), page.only.end(), key) != page.only.end();
}

inline int ColumnsFor(int count)
{
    if (page.columns > 0)
        return page.columns;
    if (page.sheet) // whole lines when they can be, and rows tall enough for what they do
        return count <= 1 ? 1 : count <= 4 ? 2 : count % 3 == 0 ? 3 : count % 2 == 0 && count <= 16 ? 2 : count <= 7 ? 2 : 3;
    return count <= 1 ? 1 : count == 3 ? 3 : count <= 5 || count == 7 || count == 8 || count == 10 ? 2 : count <= 15 ? 3 : 4;
}

// The block n: whole rows of equal blocks from edge to edge; a short last row shares its width
inline ImRect Rect(int n, int count)
{
    if (page.wideFirst && count > 1)
    {
        // Its row has the height of the others
        const int rows = 1 + (count - 1 + page.columns - 1) / ImMax(page.columns, 1);
        const float gap = page.gap * page.u, h = (page.max.y - page.min.y - gap * (rows - 1)) / rows;
        if (n == 0)
            return ImRect(page.min, ImVec2(page.max.x, ImFloor(page.min.y + h)));
        const ImVec2 min = page.min;
        page.wideFirst = false;
        page.min.y += h + gap;
        const ImRect rest = Rect(n - 1, count - 1);
        page.min = min;
        page.wideFirst = true;
        return rest;
    }
    const int columns = ImMin(ColumnsFor(count), ImMax(count, 1));
    const int rows = (count + columns - 1) / columns;
    const float gap = page.gap * page.u, width = page.max.x - page.min.x, height = page.max.y - page.min.y;
    int column = n % columns, row = n / columns;
    if (page.byColumn)
        column = n / rows, row = n % rows;
    const int inRow = !page.byColumn && row == rows - 1 && count % columns != 0 ? count % columns : columns;
    const float w = (width - gap * (inRow - 1)) / inRow, h = (height - gap * (rows - 1)) / rows;
    const ImVec2 a(ImFloor(page.min.x + column * (w + gap)), ImFloor(page.min.y + row * (h + gap)));
    return ImRect(a, ImVec2(ImFloor(a.x + w), ImFloor(a.y + h)));
}

inline int PanelFor(const char* label, int order)
{
    if (!page.byOrder.empty())
        return order < (int) page.byOrder.size() ? page.byOrder[order] : -1;
    if (label != nullptr)
        if (const auto known = page.panelOf.find(Key(label)); known != page.panelOf.end())
            return known->second;
    return page.panel;
}

inline ImVec4 Mixed(const ImVec4& a, const ImVec4& b, float t) { return ImVec4(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t, a.w); }

// Short forms of the long names, for where the whole one would need a small letter
#pragma execution_character_set(push, "utf-8")
inline std::string Brief(const std::string& name)
{
    static const std::map<std::string, std::string> table = {
        { "Usar colores del tema", "Colores del tema" },
        { "Cambiar tipo de overlay", "Tipo de overlay" },
        { "Change overlay type", "Overlay type" },
        { "Mudar tipo de overlay", "Tipo de overlay" },
        { "Сменить тип оверлея", "Тип оверлея" },
        { "Espacio de color de entrada", "Espacio de color" },
        { "MV a resolución de pantalla", "MV a pantalla" },
        { "Режим производительности", "Режим скорости" },
        { "Cámara: plano cercano", "Plano cercano" },
        { "Cámara: plano lejano", "Plano lejano" },
        { "Espaço de cor de entrada", "Espaço de cor" },
        { "Цветовое пространство входа", "Цвет входа" },
        { "Input Color Space", "Colour space" },
        { "Historial de salida", "Historial final" },
        { "Reutilização de quadros", "Reutilizar quadros" },
        { "Use Theme Colors", "Theme colours" },
        { "Latencia estimada ILION", "Latencia ILION" },
        { "ILION estimated latency", "ILION latency" },
        { "Usar shaders precompilados", "Shaders incluidos" },
        { "Use Precompiled Shaders", "Built-in shaders" },
        { "Desactivar mensaje de inicio", "Sin aviso inicial" },
        { "Disable Splash message", "No start notice" },
        { "Buscar actualizaciones", "Actualizaciones" },
        { "Mínimo de DRS forzado", "DRS mínimo" },
        { "Máximo de DRS forzado", "DRS máximo" },
        { "DRS Override Minimum", "DRS minimum" },
        { "DRS Override Maximum", "DRS maximum" },
        { "Activar mejoras gráficas", "Mejoras de color" },
        { "Enable graphics enhancements", "Enhancements" },
        { "Reutilización de cuadros", "Reutilizar cuadros" },
        { "Intensidad de nitidez", "Fuerza de nitidez" },
        { "Opacidad y movimiento de transparencias", "Transparencias" },
        { "Vectores de movimiento de reflejos", "Movimiento de reflejos" },
        { "Color antes de transparencias", "Color previo" },
        { "Guía de profundidad de campo", "Profundidad de campo" },
        { "Guía SSS (color antes de la niebla)", "Guía SSS" },
        { "Máscara de desoclusión", "Desoclusión" },
        { "Respuesta a movimientos rápidos", "Movimientos rápidos" },
        { "Tamaño del fotograma generado", "Tamaño generado" },
        { "Límite de FPS finales", "FPS finales" },
        { "Final FPS limit", "Final FPS" },
        { "Limite de FPS finais", "FPS finais" },
    };
    const auto known = table.find(name);
    return known != table.end() ? known->second : name;
}
#pragma execution_character_set(pop)

inline float FitSize(ImFont* font, float size, float minimum, float width, const char* text)
{
    while (size > minimum && font->CalcTextSizeA(size, FLT_MAX, 0.0f, text).x > width)
        size -= 0.5f;
    return size;
}

// The frame of the Industrial pages: ground, thin edge and a strip with its name after a green mark; 36 units of strip
constexpr float frameHead = 36.0f;
inline void Frame(ImDrawList* draw, const ImVec2& a, const ImVec2& b, const char* title, float right = 0.0f)
{
    const float u = page.u, head = ImFloor(frameHead * u);
    draw->AddRectFilled(a, b, ImGui::ColorConvertFloat4ToU32(ShellPal::Panel), 4.0f * u);
    draw->AddRectFilled(a, ImVec2(b.x, a.y + head), ImGui::ColorConvertFloat4ToU32(ShellPal::PanelHi), 4.0f * u, ImDrawFlags_RoundCornersTop);
    draw->AddRectFilled(ImVec2(a.x, a.y + 9.0f * u), ImVec2(a.x + 3.0f * u, a.y + head - 9.0f * u), ImGui::ColorConvertFloat4ToU32(ShellPal::Green));
    draw->AddLine(ImVec2(a.x, a.y + head), ImVec2(b.x, a.y + head), ImGui::ColorConvertFloat4ToU32(ShellPal::Line), 1.0f);
    draw->AddRect(a, b, ImGui::ColorConvertFloat4ToU32(ShellPal::Line), 4.0f * u);
    if (title != nullptr)
    {
        const float size = FitSize(page.bold, 18.0f * letter * u, 13.0f * u, b.x - a.x - 30.0f * u - right, title);
        draw->AddText(page.bold, size, ImVec2(ImFloor(a.x + 15.0f * u), ImFloor(a.y + (head - size) * 0.5f)), ImGui::ColorConvertFloat4ToU32(ShellPal::Text), title);
    }
}

// A block being drawn: its ground and name, and the cursor on the place of the control
struct Block
{
    bool shown = false;
    ImRect rect, control;

    Block(const char* label, bool wantsControl = true, bool isButton = false)
    {
        ImGuiContext& g = *GImGui;
        _window = page.window;
        std::string title = page.name;
        page.name.clear();
        if (!page.forced.empty() && (label == nullptr || Wanted(label)))
        {
            title = page.forced;
            page.forced.clear();
        }
        if (title.empty() && label != nullptr)
            if (const auto known = page.alias.find(Key(label)); known != page.alias.end())
                title = known->second;
        if (title.empty() && label != nullptr && !isButton)
            title.assign(label, ImGui::FindRenderedTextEnd(label));

        const int n = page.index;
        shown = label == nullptr || Wanted(label);
        if (shown)
            page.asked++;
        shown = shown && (page.limit == 0 || n < page.limit) && page.asked > page.from;
        page.last.clear();
        if (shown)
            page.index++;
        if (n >= page.count || page.probe) // counted this frame, drawn from the next one
            shown = false;
        Panel* panel = nullptr;
        int row = 0;
        if (!page.panels.empty())
        {
            const int which = page.index > n ? PanelFor(label, n) : -1;
            if (which >= 0 && which < (int) page.panels.size())
            {
                panel = &page.panels[which];
                row = panel->now++;
            }
            shown = shown && panel != nullptr && row < panel->count;
        }
        if (page.sheet)
        {
            // A row of a sheet: a panel of its own, in step with the others of its line
            static Panel cell;
            cell.count = 1;
            cell.rect = Rect(n, page.count);
            panel = &cell;
        }
        const bool piloted = page.piloted, toggle = page.toggle;
        page.piloted = page.toggle = false;
        page.cornerRect = ImRect();
        const std::string corner = std::move(page.corner);
        page.corner.clear();
        if (!shown)
        {
            g.LastItemData = ImGuiLastItemData();
            g.NextItemData.ClearFlags();
            return;
        }

        const float u = page.u;
        if (panel != nullptr)
        {
            const float each = panel->rect.GetHeight() / panel->count;
            rect = ImRect(ImVec2(panel->rect.Min.x, ImFloor(panel->rect.Min.y + each * row)), ImVec2(panel->rect.Max.x, ImFloor(panel->rect.Min.y + each * (row + 1))));
        }
        else
            rect = Rect(n, page.count);
        const bool framed = page.framed;
        const float pad = (framed ? 15.0f : 24.0f) * u;
        const float tall = (rect.GetHeight()) / u;
        // The letters of the Industrial pages; in Clean Olive bigger, less in the low rows of a loaded page
        const float grown = 1.0f + (letter - 1.0f) * ImClamp((tall - 26.0f) / 14.0f, 0.45f, 1.0f);
        const float k = framed ? 0.76f * grown : 1.0f;
        const float height = ImFloor(ImClamp(tall * 0.31f, 44.0f, 76.0f) * u);
        const float nameSize = ImClamp(tall * 0.135f, 22.0f, 31.0f) * u;
        const float groupSize = page.group.empty() ? 0.0f : 18.0f * u;
        const float between = ImClamp(tall * 0.09f, 9.0f, 22.0f) * u;
        const float whole = (title.empty() ? 0.0f : nameSize + between) + (groupSize > 0.0f ? groupSize + 6.0f * u : 0.0f) + height;
        float y = ImFloor(rect.Min.y + (rect.GetHeight() - whole) * 0.5f);

        ImDrawList* draw = _window->DrawList;
        _skip = _window->SkipItems;
        _window->SkipItems = false;
        _cursor = _window->DC.CursorPos;
        _previous = _window->DC.CursorPosPrevLine;
        _most = _window->DC.CursorMaxPos;
        _ideal = _window->DC.IdealMaxPos;
        _line = _window->DC.CurrLineSize;
        _lastLine = _window->DC.PrevLineSize;
        _base = _window->DC.CurrLineTextBaseOffset;
        _lastBase = _window->DC.PrevLineTextBaseOffset;
        _same = _window->DC.IsSameLine;
        _pushed = true;
        page.inside = true;

        const float reserve = page.reserve * u;
        page.reserve = 0.0f;
        if (framed && panel == nullptr)
        {
            // Name, group, key and pilot in the strip; the control alone under it
            ImGui::PushClipRect(ImMax(rect.Min, page.clip.Min), ImMax(ImMax(rect.Min, page.clip.Min), ImMin(rect.Max, page.clip.Max)), false);
            float right = piloted ? 26.0f * u : 0.0f;
            const float middle = rect.Min.y + frameHead * u * 0.5f;
            if (!corner.empty())
            {
                const float keyWidth = page.bold->CalcTextSizeA(14.0f * letter * u, FLT_MAX, 0.0f, corner.c_str()).x + 18.0f * u;
                page.cornerRect = ImRect(ImVec2(ImFloor(rect.Max.x - pad - right - keyWidth), ImFloor(middle - 12.0f * u)), ImVec2(ImFloor(rect.Max.x - pad - right), ImFloor(middle + 12.0f * u)));
                right += keyWidth + 8.0f * u;
            }
            const float groupWidth = page.group.empty() ? 0.0f : page.text->CalcTextSizeA(14.0f * letter * u, FLT_MAX, 0.0f, page.group.c_str()).x + 12.0f * u;
            const bool besideName = groupWidth > 0.0f && page.bold->CalcTextSizeA(18.0f * letter * u, FLT_MAX, 0.0f, title.c_str()).x + groupWidth + 30.0f * u + right < rect.GetWidth();
            if (page.bold->CalcTextSizeA(16.0f * letter * u, FLT_MAX, 0.0f, title.c_str()).x > rect.GetWidth() - 30.0f * u - right)
                title = Brief(title);
            Frame(draw, rect.Min, rect.Max, title.c_str(), right);
            if (besideName)
                draw->AddText(page.text, 14.0f * letter * u, ImVec2(ImFloor(rect.Max.x - pad - right - groupWidth + 12.0f * u), ImFloor(middle - 7.0f * letter * u)), ImGui::GetColorU32(ShellPal::Text2), page.group.c_str());
            if (piloted)
                Lamp(draw, ImVec2(rect.Max.x - pad - 5.0f * u, middle), 5.0f * u, page.pilot);
            const float room = rect.GetHeight() - frameHead * u, high = ImFloor(ImClamp(room / u * 0.62f, 30.0f, 42.0f) * u), y = ImFloor(rect.Min.y + frameHead * u + (room - high) * 0.5f);
            control = ImRect(ImVec2(ImFloor(rect.Min.x + pad), y), ImVec2(ImFloor(rect.Max.x - pad), y + high));
            if (wantsControl)
                Prepare(17.0f * letter * u);
            return;
        }
        ImGui::PushClipRect(ImMax(rect.Min, page.clip.Min), ImMax(ImMax(rect.Min, page.clip.Min), ImMin(rect.Max, page.clip.Max)), false);
        if (panel == nullptr)
            draw->AddRectFilled(rect.Min, rect.Max, ImGui::ColorConvertFloat4ToU32(ShellPal::Panel), shellCardRound);
        else if (!page.sheet || rect.Min.y > page.min.y + 4.0f)
            draw->AddLine(ImVec2(rect.Min.x + pad, rect.Min.y), ImVec2(rect.Max.x - pad, rect.Min.y), ImGui::GetColorU32(ShellPal::Line), 1.0f);
        if (page.sheet && rect.Min.x > page.min.x + 4.0f)
            draw->AddLine(ImVec2(rect.Min.x, rect.Min.y + 6.0f * u), ImVec2(rect.Min.x, rect.Max.y - 6.0f * u), ImGui::GetColorU32(ShellPal::Line), 1.0f);
        page.last = title;
        // The technologies that are turned on or off in a block stand out from the settings around them
        const bool technology = wantsControl && (title == "Neural Rendering" || title == "Ray Reconstruction");
        const bool white = White();
        const ImVec4 nameTone = technology ? white ? ShellPal::Green : InfoGold : white && panel != nullptr ? ShellPal::Text2 : ShellPal::Text;
        if (panel == nullptr && piloted)
            Lamp(draw, ImVec2(rect.Max.x - 24.0f * u, rect.Min.y + 24.0f * u), 6.5f * u, page.pilot);
        const float width = rect.GetWidth() - pad * 2.0f;
        // A row of a wide panel: the name at the left, its control at the right
        const bool beside = panel != nullptr && (toggle || page.sheet || rect.GetWidth() > (framed ? 290.0f : page.compact ? 400.0f : 520.0f) * u) && !title.empty();
        const float rowControl = ImFloor((framed ? ImClamp(tall * 0.70f, 26.0f, 38.0f) : ImClamp(tall * 0.56f, 40.0f, 60.0f)) * u), nameWidth = toggle ? ImFloor(width - 68.0f * u) : ImFloor(width * (framed ? 0.40f : 0.44f));
        if (beside)
        {
            // A long name goes without its remark before going in a tiny letter
            if (const size_t remark = title.find(" ("); remark != std::string::npos && page.bold->CalcTextSizeA(21.0f * k * u, FLT_MAX, 0.0f, title.c_str()).x > nameWidth - 12.0f * u)
                title.resize(remark);
            if (page.bold->CalcTextSizeA(24.0f * k * u, FLT_MAX, 0.0f, title.c_str()).x > nameWidth - 12.0f * u)
                title = Brief(title);
            const float size = FitSize(page.bold, 24.0f * k * u, (framed ? 13.0f : 15.0f) * u, nameWidth - 12.0f * u, title.c_str());
            // With room, what it does under its name
            std::string about;
            const float wide = nameWidth - 16.0f * u;
            float small_ = (White() ? 16.0f : 14.0f * grown) * u;
            if (White() && !page.group.empty())
                about = page.group;
            else
            if (page.explain && tall >= 54.0f && rect.GetWidth() > (toggle ? 300.0f : 420.0f) * u) // narrower, only on hover
                if (const auto known = Tips().find(page.last); known != Tips().end())
                    {
                    about = FitLines(page.text, small_, wide, rect.GetHeight() - size - 18.0f * u, known->second);
                    if (grown > 1.0f && about.size() > 3 && about.compare(about.size() - 3, 3, "...") == 0)
                    {
                        // Cut by the bigger letter: whole in the usual one
                        small_ = 14.0f * u;
                        about = FitLines(page.text, small_, wide, rect.GetHeight() - size - 18.0f * u, known->second);
                    }
                }
            const float below = about.empty() ? 0.0f : page.text->CalcTextSizeA(small_, FLT_MAX, wide, about.c_str()).y + 5.0f * u;
            const float nameY = ImFloor((rect.Min.y + rect.Max.y - size - below) * 0.5f);
            draw->AddText(page.bold, size, ImVec2(rect.Min.x + pad, nameY), ImGui::GetColorU32(nameTone), title.c_str());
            if (white && piloted && !toggle)
                Lamp(draw, ImVec2(rect.Min.x + pad + nameWidth - 14.0f * u, (rect.Min.y + rect.Max.y) * 0.5f), 5.5f * u, page.pilot);
            if (!about.empty())
                draw->AddText(page.text, small_, ImVec2(rect.Min.x + pad, ImFloor(nameY + size + 5.0f * u)), ImGui::GetColorU32(white && !page.group.empty() ? ShellPal::Green : ShellPal::Text2), about.c_str(), nullptr, wide);
            title.clear();
        }
        if (groupSize > 0.0f && !(white && beside))
        {
            draw->AddText(page.bold, groupSize, ImVec2(rect.Min.x + pad, y), ImGui::GetColorU32(ShellPal::Green), page.group.c_str());
            y += groupSize + 6.0f * u;
        }
        if (!title.empty())
        {
            if (page.bold->CalcTextSizeA(21.0f * u, FLT_MAX, 0.0f, title.c_str()).x > width)
                title = Brief(title);
            float room = width;
            if (!corner.empty() && panel == nullptr)
            {
                const float keyWidth = page.bold->CalcTextSizeA(18.0f * u, FLT_MAX, 0.0f, corner.c_str()).x + 24.0f * u, half = 16.0f * u, middle = y + nameSize * 0.5f;
                page.cornerRect = ImRect(ImVec2(ImFloor(rect.Max.x - pad - keyWidth), ImFloor(middle - half)), ImVec2(ImFloor(rect.Max.x - pad), ImFloor(middle + half)));
                room -= keyWidth + 12.0f * u;
                if (page.bold->CalcTextSizeA(19.0f * u, FLT_MAX, 0.0f, title.c_str()).x > room)
                    title = Brief(title);
            }
            const float size = FitSize(page.bold, nameSize, 15.0f * u, room, title.c_str());
            draw->AddText(page.bold, size, ImVec2(rect.Min.x + pad, y + (nameSize - size) * 0.5f), ImGui::GetColorU32(nameTone), title.c_str());
            y += nameSize + between;
        }
        y = ImFloor(y);
        control = ImRect(ImVec2(ImFloor(rect.Min.x + pad), y), ImVec2(ImFloor(rect.Max.x - pad), y + height));
        if (beside)
        {
            const float top = ImFloor((rect.Min.y + rect.Max.y - rowControl) * 0.5f);
            control = ImRect(ImVec2(ImFloor(rect.Min.x + pad + nameWidth), top), ImVec2(ImFloor(rect.Max.x - pad), top + rowControl));
            if (toggle)
            {
                control.Min.x = ImFloor(control.Max.x - (framed ? 46.0f : 60.0f) * u);
                if (reserve > 0.0f)
                    page.cornerRect = ImRect(ImVec2(ImFloor(control.Min.x - reserve - 8.0f * u), control.Min.y), ImVec2(ImFloor(control.Min.x - 8.0f * u), control.Max.y));
            }
            else if (white && !corner.empty())
            {
                const float keyWidth = page.bold->CalcTextSizeA(18.0f * u, FLT_MAX, 0.0f, corner.c_str()).x + 24.0f * u, middle = (control.Min.y + control.Max.y) * 0.5f;
                page.cornerRect = ImRect(ImVec2(ImFloor(control.Max.x - keyWidth), ImFloor(middle - 16.0f * u)), ImVec2(control.Max.x, ImFloor(middle + 16.0f * u)));
                control.Max.x = ImFloor(control.Max.x - keyWidth - 12.0f * u);
            }
            else if (reserve > 0.0f)
            {
                page.cornerRect = ImRect(ImVec2(ImFloor(control.Max.x - reserve), control.Min.y), control.Max);
                control.Max.x = ImFloor(control.Max.x - reserve - 8.0f * u);
            }
        }
        if (!wantsControl)
            return;

        Prepare(ImFloor((panel != nullptr ? 21.0f * k : ImClamp(tall * 0.135f, 21.0f, 27.0f)) * u));
    }

    // The letter and the cursor of the control
    void Prepare(float size)
    {
        ImGui::PushFont(page.text, size);
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2((page.framed ? 12.0f : 16.0f) * page.u, ImFloor((control.GetHeight() - ImGui::GetFontSize()) * 0.5f)));
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, shellRound);
        _styled = true;
        _window->DC.CursorPos = control.Min;
        _window->DC.CurrLineSize = ImVec2(0.0f, 0.0f);
        _window->DC.CurrLineTextBaseOffset = 0.0f;
        _window->DC.IsSameLine = false;
        ImGui::SetNextItemWidth(control.GetWidth());
    }

    ~Block() { End(); }
    ImGuiWindow* window() const { return _window; }

    // Also with the list of a combo open: the window of the page is not the current one then
    void End()
    {
        if (!_pushed)
            return;
        _pushed = false;
        if (_styled)
        {
            ImGui::PopStyleVar(2);
            ImGui::PopFont();
        }
        _window->DrawList->PopClipRect();
        _window->ClipRect = _window->DrawList->_ClipRectStack.back();
        _window->DC.CursorPos = _cursor;
        _window->DC.CursorPosPrevLine = _previous;
        _window->DC.CursorMaxPos = _most;
        _window->DC.IdealMaxPos = _ideal;
        _window->DC.CurrLineSize = _line;
        _window->DC.PrevLineSize = _lastLine;
        _window->DC.CurrLineTextBaseOffset = _base;
        _window->DC.PrevLineTextBaseOffset = _lastBase;
        _window->DC.IsSameLine = _same;
        _window->SkipItems = _skip;
        page.inside = false;
    }

  private:
    ImGuiWindow* _window = nullptr;
    ImVec2 _cursor, _previous, _most, _ideal, _line, _lastLine;
    float _base = 0.0f, _lastBase = 0.0f;
    bool _same = false, _skip = false, _pushed = false, _styled = false;
};

// The label of the control without its text (the block has it), the same id
inline std::string Bare(const char* label)
{
    if (const char* id = std::strstr(label, "###"))
        return id;
    if (label[0] == '#' && label[1] == '#')
        return label;
    return std::string("###") + label;
}

// Parts of one field, one of them lit; returns the part pressed or -1
inline const char* offOn[2] = { "Off", "On" };
inline bool IsOff(const char* name) { return strcmp(name, offOn[0]) == 0; }

inline int Parts(const ImRect& box, const char* const* names, int count, int current, ImGuiID id)
{
    ImDrawList* draw = ImGui::GetWindowDrawList();
    const bool framed = page.framed, white = White();
    if (white)
        draw->AddRect(box.Min, box.Max, ImGui::GetColorU32(ShellPal::Text2), shellRound);
    else
        draw->AddRectFilled(box.Min, box.Max, ImGui::GetColorU32(ShellPal::Field), shellRound);
    if (framed)
        draw->AddRect(box.Min, box.Max, ImGui::GetColorU32(ShellPal::Line), shellRound);
    const float inset = white ? 0.0f : ImFloor((framed ? 3.0f : 5.0f) * page.u), width = (box.GetWidth() - inset * 2.0f) / count;
    int pressed = -1;
    ImGuiLastItemData last = GImGui->LastItemData;
    // One size for all of them: the one the longest name needs
    float letter = ImGui::GetFontSize();
    for (int i = 0; i < count; i++)
        letter = ImMin(letter, FitSize(ImGui::GetFont(), letter, (framed ? 12.0f : 14.0f) * page.u, width - (White() ? 16.0f : framed ? 6.0f : 10.0f) * page.u, std::string(names[i], ImGui::FindRenderedTextEnd(names[i])).c_str()));
    for (int i = 0; i < count; i++)
    {
        const ImRect part(ImVec2(ImFloor(box.Min.x + inset + width * i), box.Min.y + inset),
                          ImVec2(ImFloor(box.Min.x + inset + width * (i + 1)), box.Max.y - inset));
        const ImGuiID partId = i == 0 ? id : ImHashData(&i, sizeof(i), id);
        bool hovered = false, held = false;
        if (ImGui::ItemAdd(part, partId))
        {
            if (ImGui::ButtonBehavior(part, partId, &hovered, &held))
                pressed = i;
            ImGui::RenderNavCursor(part, partId);
        }
        if (i == 0 || hovered)
            last = GImGui->LastItemData;
        const bool off = IsOff(names[i]); // off is chosen, not lit: it never takes the accent
        if (white)
        {
            // A strip cut in parts, the chosen one in black; grey when what is chosen is off
            if (i == current || hovered)
                draw->AddRectFilled(part.Min, part.Max, ImGui::GetColorU32(i != current ? ShellPal::PanelHi : off ? Mixed(ShellPal::Dim, ShellPal::Text, 0.25f) : ShellPal::Text), shellRound);
            else if (i > 0 && i - 1 != current)
                draw->AddLine(part.Min, ImVec2(part.Min.x, part.Max.y), ImGui::GetColorU32(ShellPal::Line), 1.0f);
        }
        else if (i == current && framed)
        {
            // Lit as the keys of this interface: dark green with its edge
            const ImVec4 tone = off ? ShellPal::Text2 : Chosen();
            draw->AddRectFilled(part.Min, part.Max, ImGui::GetColorU32(Mixed(ShellPal::Panel, tone, off ? 0.16f : 0.24f)), shellRound);
            draw->AddRect(part.Min, part.Max, ImGui::GetColorU32(tone), shellRound, 0, 1.0f);
        }
        else if (i == current)
            draw->AddRectFilled(part.Min, part.Max, ImGui::GetColorU32(off ? Mixed(ShellPal::PanelHi, ShellPal::Text, 0.14f) : ShellPal::Green),
                                ImMax(shellRound - inset * 0.6f, 2.0f));
        else if (hovered)
            draw->AddRectFilled(part.Min, part.Max, ImGui::GetColorU32(ShellPal::PanelHi), ImMax(shellRound - inset * 0.6f, 2.0f));
        const char* end = ImGui::FindRenderedTextEnd(names[i]);
        const std::string name(names[i], end);
        const float size = letter;
        const ImVec2 t = ImGui::GetFont()->CalcTextSizeA(size, FLT_MAX, 0.0f, name.c_str());
        draw->AddText(ImGui::GetFont(), size, ImVec2(ImFloor((part.Min.x + part.Max.x - t.x) * 0.5f), ImFloor((part.Min.y + part.Max.y - t.y) * 0.5f)),
                      ImGui::GetColorU32(i == current && (!off || white) && !framed ? OnAccent : i == current ? ShellPal::Text : Mixed(ShellPal::Text2, ShellPal::Text, 0.4f)), name.c_str());
    }
    GImGui->LastItemData = last; // the tooltip of the control answers on any of its parts
    return pressed;
}

// The small key beside the name of the last block (page.corner, given before its control); true when it is pressed
inline bool Corner(const char* id, const char* text, bool lit)
{
    if (!page.on || page.cornerRect.GetWidth() <= 0.0f)
        return false;
    ImGuiWindow* window = page.window;
    const ImRect box = page.cornerRect;
    page.cornerRect = ImRect();
    const bool skip = window->SkipItems;
    window->SkipItems = false;
    ImGui::PushClipRect(ImMax(box.Min, page.clip.Min), ImMax(ImMax(box.Min, page.clip.Min), ImMin(box.Max, page.clip.Max)), false);
    const ImGuiID key = window->GetID(id);
    bool hovered = false, held = false, pressed = false;
    if (ImGui::ItemAdd(box, key))
    {
        pressed = ImGui::ButtonBehavior(box, key, &hovered, &held);
        ImGui::RenderNavCursor(box, key);
    }
    window->DrawList->AddRectFilled(box.Min, box.Max, ImGui::GetColorU32(lit ? White() ? ShellPal::Text : ShellPal::Green : hovered ? Mixed(ShellPal::PanelHi, ShellPal::Text, 0.14f) : ShellPal::PanelHi), White() ? shellRound : box.GetHeight() * 0.5f);
    const float size = (page.framed ? 14.0f * letter : 18.0f) * page.u, wide = page.bold->CalcTextSizeA(size, FLT_MAX, 0.0f, text).x;
    const bool white = White();
    if (white && !lit)
        window->DrawList->AddRect(box.Min, box.Max, ImGui::GetColorU32(ShellPal::Dim), shellRound);
    window->DrawList->AddText(page.bold, size, ImVec2(ImFloor((box.Min.x + box.Max.x - wide) * 0.5f), ImFloor((box.Min.y + box.Max.y - size) * 0.5f)),
                              ImGui::GetColorU32(lit ? OnAccent : ShellPal::Text), text);
    ImGui::PopClipRect();
    window->SkipItems = skip;
    return pressed;
}

inline bool Switch(const char* label, bool* value)
{
    if (!page.piloted)
        Pilot(*value ? PilotOn : PilotOff);
    page.toggle = (page.sheet || !page.panels.empty()) && (page.framed || White() || (page.compact && PanelFor(label, page.index) > 0));
    const bool slim = page.toggle;
    Block block(label);
    page.piloted = page.toggle = false;
    if (!block.shown)
        return false;
    if (slim)
    {
        // The whole row answers; the switch at its right is only the drawing
        const ImGuiID id = ImGui::GetCurrentWindow()->GetID(label);
        const float u = page.u;
        const ImRect row(ImVec2(block.rect.Min.x + 10.0f * u, block.rect.Min.y + 2.0f * u), ImVec2(block.rect.Max.x - 10.0f * u, block.rect.Max.y - 2.0f * u));
        bool hovered = false, held = false, changed = false;
        if (ImGui::ItemAdd(row, id))
        {
            changed = ImGui::ButtonBehavior(row, id, &hovered, &held);
            ImGui::RenderNavCursor(row, id);
        }
        if (changed)
        {
            *value = !*value;
            ImGui::MarkItemEdited(id);
        }
        const float half = (page.framed ? 11.0f : 15.0f) * u, y = (block.control.Min.y + block.control.Max.y) * 0.5f;
        const ImRect track(ImVec2(block.control.Min.x, y - half), ImVec2(block.control.Max.x, y + half));
        ImDrawList* draw = ImGui::GetWindowDrawList();
        if (White())
        {
            const float in = ImFloor(4.0f * u), side = track.GetHeight() - in * 2.0f, x = *value ? track.Max.x - in - side : track.Min.x + in;
            draw->AddRectFilled(track.Min, track.Max, ImGui::GetColorU32(*value ? ShellPal::Green : hovered ? ShellPal::Text2 : ShellPal::Dim), shellRound);
            draw->AddRectFilled(ImVec2(x, track.Min.y + in), ImVec2(x + side, track.Max.y - in), ImGui::GetColorU32(OnAccent), shellRound * 0.6f);
            return changed;
        }
        if (page.framed)
        {
            draw->AddRectFilled(track.Min, track.Max, ImGui::GetColorU32(*value ? Mixed(ShellPal::Panel, ShellPal::Green, 0.38f) : hovered ? ShellPal::PanelHi : ShellPal::Field), half);
            draw->AddRect(track.Min, track.Max, ImGui::GetColorU32(*value ? ShellPal::Green : ShellPal::Dim), half);
        }
        else
        draw->AddRectFilled(track.Min, track.Max, ImGui::GetColorU32(*value ? ShellPal::Green : hovered ? Mixed(ShellPal::PanelHi, ShellPal::Text, 0.14f) : ShellPal::PanelHi), half);
        draw->AddCircleFilled(ImVec2(*value ? track.Max.x - half : track.Min.x + half, y), half - 4.0f * u, ImGui::GetColorU32(*value ? page.framed ? ShellPal::Green : OnAccent : ShellPal::Text2));
        return changed;
    }
    const int pressed = Parts(block.control, offOn, 2, *value ? 1 : 0, ImGui::GetCurrentWindow()->GetID(label));
    if (pressed < 0 || (pressed == 1) == *value)
        return false;
    *value = pressed == 1;
    ImGui::MarkItemEdited(GImGui->LastItemData.ID);
    return true;
}

// One of a few options; returns the one pressed or -1
inline int Choice(const char* id, const char* name, const char* const* names, int count, int current)
{
    Name(name);
    if (!page.piloted && current >= 0 && strcmp(id, "##TileVsync") != 0) // the game's V-Sync is neither on nor off
        for (int i = 0; i < count; i++)
            if (IsOff(names[i])) // one of its options is off
                Pilot(i == current ? PilotOff : page.chosen);
    Block block(id);
    page.piloted = false;
    if (!block.shown)
        return -1;
    const int pressed = Parts(block.control, names, count, current, ImGui::GetCurrentWindow()->GetID(id));
    return pressed == current ? -1 : pressed;
}

// A fact: its name and its value, with a pilot when it has a state
inline void Fact(const char* name, const char* value, const ImVec4& colour, const ImVec4* pilot = nullptr)
{
    Name(name);
    Block block(nullptr, false);
    if (!block.shown)
        return;
    const float u = page.u, height = block.control.GetHeight();
    float x = block.control.Min.x;
    ImDrawList* draw = ImGui::GetWindowDrawList();
    if (White() && !page.panels.empty())
    {
        // Against the right edge, its pilot before it
        const float size = FitSize(page.bold, 23.0f * u, 14.0f * u, block.control.GetWidth() - 26.0f * u, value), left = block.control.Max.x - page.bold->CalcTextSizeA(size, FLT_MAX, 0.0f, value).x;
        if (pilot != nullptr)
            draw->AddCircleFilled(ImVec2(left - 16.0f * u, block.control.Min.y + height * 0.5f), 5.5f * u, ImGui::GetColorU32(*pilot));
        draw->AddText(page.bold, size, ImVec2(ImFloor(left), ImFloor(block.control.Min.y + (height - size) * 0.5f)), ImGui::GetColorU32(colour), value);
        return;
    }
    if (pilot != nullptr)
    {
        draw->AddCircleFilled(ImVec2(x + 7.0f * u, block.control.Min.y + height * 0.5f), 6.5f * u, ImGui::GetColorU32(*pilot));
        x += 26.0f * u;
    }
    const float size = FitSize(page.bold, (page.framed ? 18.0f * letter : 29.0f) * u, (page.framed ? 13.0f : 14.0f) * u, block.control.Max.x - x, value);
    draw->AddText(page.bold, size, ImVec2(x, ImFloor(block.control.Min.y + (height - size) * 0.5f)), ImGui::GetColorU32(colour), value);
}

// The grid of a page, open while it lives: the sources drawn inside give their controls to its blocks. The blocks are
// counted in every frame and laid out with the count of the last one
struct Grid
{
    Grid(const char* id, ImVec2 min, ImVec2 max, int columns = 0, bool byColumn = false, std::initializer_list<const char*> panels = {})
    {
        _count = &Counts()[ImGui::GetCurrentWindow()->GetID(id)];
        page.on = true;
        page.inside = false;
        page.window = ImGui::GetCurrentWindow();
        page.clip = page.window->ClipRect;
        page.min = min;
        page.max = max;
        page.columns = columns;
        page.byColumn = byColumn;
        page.wideFirst = false;
        page.index = page.asked = 0;
        page.count = *_count;
        _cursor = page.window->DC.CursorPos;
        page.panel = 0;
        page.lit = page.piloted = page.toggle = page.tinted = false;
        page.panelOf.clear();
        page.byOrder.clear();
        page.panels.clear();
        page.last.clear();
        page.notes.clear();
        page.sheet = sheetNext;
        page.explain = explainNext;
        sheetNext = explainNext = false;
        _gap = page.gap;
        if (page.sheet)
        {
            // One frame over the whole of it; its rows in equal cells, and what the source warns of at its foot
            _notes = &Notes()[ImGui::GetCurrentWindow()->GetID(id)];
            Frame(page.window->DrawList, min, max, panels.size() > 0 ? *panels.begin() : nullptr);
            const float u = page.u, line = 21.0f * letter * u, wide = max.x - min.x - 50.0f * u;
            float foot = 0.0f;
            const ImVec4 dim = ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled);
            std::stable_partition(_notes->begin(), _notes->end(), [&](const auto& n) { return n.first.x != dim.x || n.first.y != dim.y; });
            std::vector<std::pair<ImVec4, std::string>> lines;
            for (const auto& [colour, text] : *_notes)
            {
                std::string whole = FitLines(page.text, 15.0f * letter * u, wide, 32.0f * letter * u, text);
                const float tall = page.text->CalcTextSizeA(15.0f * letter * u, FLT_MAX, wide, whole.c_str()).y + 6.0f * u;
                if (whole.empty() || foot + tall > (max.y - min.y) * 0.34f)
                    continue;
                foot += ImMax(tall, line);
                lines.emplace_back(colour, whole);
            }
            float y = max.y - foot - 6.0f * u;
            if (!lines.empty())
                page.window->DrawList->AddLine(ImVec2(min.x + 15.0f * u, y - 3.0f * u), ImVec2(max.x - 15.0f * u, y - 3.0f * u), ImGui::GetColorU32(ShellPal::Line), 1.0f);
            for (const auto& [colour, text] : lines)
            {
                const float tall = page.text->CalcTextSizeA(15.0f * letter * u, FLT_MAX, wide, text.c_str()).y;
                page.window->DrawList->AddCircleFilled(ImVec2(min.x + 20.0f * u, ImFloor(y + 10.0f * u)), 4.0f * u, ImGui::GetColorU32(colour));
                page.window->DrawList->AddText(page.text, 15.0f * letter * u, ImVec2(min.x + 34.0f * u, ImFloor(y + 2.0f * u)), ImGui::GetColorU32(ShellPal::Text2), text.c_str(), nullptr, wide);
                y += ImMax(tall + 6.0f * u, line);
            }
            page.gap = 0.0f;
            page.min = ImVec2(min.x, ImFloor(min.y + (frameHead + 1.0f) * u));
            page.max = ImVec2(max.x, max.y - 4.0f * u - (foot > 0.0f ? foot + 6.0f * u : 0.0f));
            panels = {};
        }
        const std::vector<float> share = std::move(weights);
        weights.clear();
        page.compact = !share.empty();
        if (panels.size() > 0)
        {
            // Equal panels side by side, from edge to edge and as tall as the page
            _rows = &Rows()[ImGui::GetCurrentWindow()->GetID(id)];
            _rows->resize(panels.size(), 0);
            const int all = (int) panels.size();
            const float between = page.gap * page.u, room = max.x - min.x - between * (all - 1);
            float left = min.x;
            ImDrawList* draw = page.window->DrawList;
            for (const char* title : panels)
            {
                const int i = (int) page.panels.size();
                Panel panel;
                panel.title = title;
                panel.count = (*_rows)[i];
                const float width = i < (int) share.size() ? room * share[i] : room / all;
                const ImVec2 a(ImFloor(left), min.y), b(ImFloor(left + width), max.y);
                left += width + between;
                if (page.framed)
                {
                    Frame(draw, a, b, title);
                    panel.rect = ImRect(ImVec2(a.x, ImFloor(a.y + (frameHead + 3.0f) * page.u)), ImVec2(b.x, ImFloor(b.y - 4.0f * page.u)));
                    page.panels.push_back(panel);
                    continue;
                }
                draw->AddRectFilled(a, b, ImGui::ColorConvertFloat4ToU32(ShellPal::Panel), shellCardRound);
                const float head = 58.0f * page.u, size = FitSize(page.bold, 25.0f * page.u, 14.0f * page.u, width - 48.0f * page.u, title);
                draw->AddText(page.bold, size, ImVec2(a.x + 24.0f * page.u, ImFloor(a.y + (head - size) * 0.5f)), ImGui::GetColorU32(Heading()), title);
                panel.rect = ImRect(ImVec2(a.x, ImFloor(a.y + head)), ImVec2(b.x, ImFloor(b.y - 6.0f * page.u)));
                page.panels.push_back(panel);
            }
        }
        const ImVec2 away(-20000.0f, -20000.0f);
        ImGui::PushClipRect(away, away, false); // the loose texts of the sources
        page.window->DC.CursorPos.y = away.y;   // and what sets a clip of its own
    }
    ~Grid()
    {
        ImGui::PopClipRect();
        *_count = page.index;
        if (_notes != nullptr)
        {
            _notes->clear();
            for (const auto& note : page.notes) // said once
                if (std::none_of(_notes->begin(), _notes->end(), [&](const auto& n) { return n.second == note.second; }))
                    _notes->push_back(note);
        }
        page.gap = _gap;
        page.sheet = page.explain = false;
        page.notes.clear();
        page.last.clear();
        if (_rows != nullptr)
            for (size_t i = 0; i < page.panels.size(); i++)
                (*_rows)[i] = page.panels[i].now;
        page.panels.clear();
        page.panelOf.clear();
        page.byOrder.clear();
        page.panel = 0;
        page.on = false;
        page.open = false;
        page.only.clear();
        page.never.clear();
        page.name.clear();
        page.forced.clear();
        page.group.clear();
        page.wideFirst = false;
        page.limit = page.from = 0;
        ImGuiWindow* window = page.window;
        window->DC.CursorPos = _cursor;
        window->DC.CursorMaxPos = _cursor; // the page always fits: no scrollbar
        window->DC.IdealMaxPos = window->DC.CursorMaxPos;
        window->DC.CurrLineSize = window->DC.PrevLineSize = ImVec2(0.0f, 0.0f);
        window->DC.IsSameLine = false;
        page.window = nullptr;
    }

  private:
    static std::map<ImGuiID, int>& Counts()
    {
        static std::map<ImGuiID, int> counts;
        return counts;
    }
    static std::map<ImGuiID, std::vector<int>>& Rows()
    {
        static std::map<ImGuiID, std::vector<int>> rows;
        return rows;
    }
    static std::map<ImGuiID, std::vector<std::pair<ImVec4, std::string>>>& Notes()
    {
        static std::map<ImGuiID, std::vector<std::pair<ImVec4, std::string>>> notes;
        return notes;
    }
    std::vector<std::pair<ImVec4, std::string>>* _notes = nullptr;
    float _gap = 16.0f;
    std::vector<int>* _rows = nullptr;
    int* _count;
    ImVec2 _cursor;
};

inline void Only(std::initializer_list<const char*> keys) { page.only.assign(keys.begin(), keys.end()); }
inline void Never(std::initializer_list<const char*> keys) { page.never.assign(keys.begin(), keys.end()); }
} // namespace Tiles
