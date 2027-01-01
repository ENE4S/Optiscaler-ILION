// ILION dev.57: the new interface of the menu, the approved prototype (ILION-V1.2-dev-trabajo/prototipo-ui) drawn
// inside the game. Included by menu_common.cpp only, it uses its helpers and the tabs it already has: every control
// shown is the real one of ILION, every state is read from what runs. Nothing here is sample data.
//
// Geometry: the prototype's own numbers, a window of 1600 x 1000 units, scaled to the screen. P() turns a point of the
// prototype into a point of the screen, U() a length; Q() is the way back.

#pragma execution_character_set(push, "utf-8")

namespace IlionShell
{
static float W = 1600.0f; // 1760 in the designs on trial, which have the information panel at the right
static float H = 1000.0f; // 1012 in the designs on trial: air under the last row
// ILION dev.73: the Compact presentation's window, in the same design units (so the same scale and fonts)
constexpr float kCompactW = 720.0f;
constexpr float kCompactH = 960.0f;
constexpr float kSputnikW = 1120.0f; // ILION v1.4.1.1: SPUTNIK, one screen
constexpr float kSputnikH = 760.0f;
static float sputnikH = kSputnikH;             // the window's height, from the blocks measured last frame
static float sputnikContent[3] = { 170.f, 170.f, 170.f }; // each block's controls, measured (units)

static float S = 1.0f;
static ImVec2 O;
static ImFont* fUi = nullptr;    // Bahnschrift, as the theme loads it
static ImFont* fBrand = nullptr; // Russo One, in the dll

inline float U(float v) { return v * S; }
inline ImVec2 P(float x, float y) { return ImVec2(O.x + x * S, O.y + y * S); }
inline ImVec2 P(const ImVec2& v) { return P(v.x, v.y); }
inline ImVec2 Q(const ImVec2& px) { return ImVec2((px.x - O.x) / S, (px.y - O.y) / S); }
inline ImVec2 Sz(float w, float h) { return ImVec2(U(w), U(h)); }
inline void At(float x, float y) { ImGui::SetCursorScreenPos(P(x, y)); }

// Text of the new interface in the four languages of the menu (the rest of the menu keeps Tr)
static const char* Lx(const char* en, const char* es, const char* pt, const char* ru)
{
    switch (Ilion::CurrentLang())
    {
    case Ilion::Lang::ES:
        return es;
    case Ilion::Lang::PT:
        return pt;
    case Ilion::Lang::RU:
        return ru;
    default:
        return en;
    }
}

// ILION dev.70: the palette of the theme in use (IlionTheme::SetShellTheme), with the same names as before
namespace pal
{
inline const ImVec4& Bg = IlionTheme::ShellPal::Bg;
inline const ImVec4& Panel = IlionTheme::ShellPal::Panel;
inline const ImVec4& PanelHi = IlionTheme::ShellPal::PanelHi;
inline const ImVec4& Field = IlionTheme::ShellPal::Field;
inline const ImVec4& Line = IlionTheme::ShellPal::Line;
inline const ImVec4& Text = IlionTheme::ShellPal::Text;
inline const ImVec4& Text2 = IlionTheme::ShellPal::Text2;
inline const ImVec4& Dim = IlionTheme::ShellPal::Dim;
inline const ImVec4& Green = IlionTheme::ShellPal::Green;
inline const ImVec4& Orange = IlionTheme::ShellPal::Orange;
inline const ImVec4& Yellow = IlionTheme::ShellPal::Yellow;
inline const ImVec4& Red = IlionTheme::ShellPal::Red;
} // namespace pal

static ImVec4 Mix(const ImVec4& a, const ImVec4& b, float t)
{
    return ImVec4(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t, a.w + (b.w - a.w) * t);
}

using IlionTheme::Design;
// Background of fields and of lists: the palette's own in the new designs
static ImVec4 FieldTone() { return Design() ? IlionTheme::ShellPal::Field : ImVec4(0.07f, 0.082f, 0.075f, 1.f); }
static ImVec4 PopupTone() { return Design() ? Mix(IlionTheme::ShellPal::Bg, IlionTheme::ShellPal::Panel, 0.6f) : ImVec4(0.05f, 0.06f, 0.055f, 0.98f); }

static ImVec4 Tone(const ImVec4& c, float a = 1.f) { return toneMapColor(ImVec4(c.x, c.y, c.z, c.w * a)); }
static ImU32 Col(const ImVec4& c, float a = 1.f) { return ImGui::GetColorU32(Tone(c, a)); }

enum class Led
{
    Off,
    Green,
    Yellow,
    Orange,
    Red
};

enum class Apply
{
    Hot,
    Reinit,
    Restart
};

static Apply lastApply = Apply::Hot;
static double lastApplyAt = -10.0;

static void SetApplied(Apply a)
{
    lastApply = a;
    lastApplyAt = ImGui::GetTime();
}

// ---------------------------------------------------------------------------------------------------------------------
// Components, as in the prototype
// ---------------------------------------------------------------------------------------------------------------------
static ImVec4 LedColor(Led l)
{
    if (Design() && (l == Led::Green || l == Led::Red))
        return l == Led::Green ? IlionTheme::PilotOn : IlionTheme::PilotOff;
    switch (l)
    {
    case Led::Green:
        return IlionTheme::ShellPilot(pal::Green); // ILION dev.72: lemon in Clean Olive
    case Led::Yellow:
        return IlionTheme::ShellPilot(pal::Yellow); // ILION dev.72: golden amber in Clean Olive
    case Led::Orange:
        return pal::Orange;
    case Led::Red:
        return pal::Red;
    default:
        return pal::Dim;
    }
}

// A pilot lamp that looks lit: halo, core and highlight
static void LedAt(ImDrawList* dl, ImVec2 c, float r, Led l)
{
    const ImVec4 col = LedColor(l);
    const ImVec2 pc = P(c);

    if (Design())
    {
        if (l != Led::Off)
            dl->AddCircleFilled(pc, U(r * 1.8f), Col(col, 0.22f));
        dl->AddCircleFilled(pc, U(r), Col(l != Led::Off ? col : Mix(pal::Panel, pal::Text2, 0.45f)));
        return;
    }

    if (l != Led::Off && IlionTheme::shellLemonPilots)
    {
        // ILION dev.73: Clean Olive: a short halo close to the lens, a thin dark rim against the olive, a brighter core
        for (int i = 3; i >= 1; i--)
            dl->AddCircleFilled(pc, U(r + i * r * 0.35f), Col(col, 0.10f * (4 - i)));
        dl->AddCircle(pc, U(r) + 1.0f, Col(ImVec4(0, 0, 0, 0.55f)), 0, 1.5f);
        dl->AddCircleFilled(pc, U(r), Col(col));
        dl->AddCircleFilled(pc, U(r * 0.5f), Col(Mix(col, ImVec4(1, 1, 1, 1), 0.55f)));
        dl->AddCircleFilled(P(c.x - r * 0.3f, c.y - r * 0.3f), U(r * 0.3f), Col(ImVec4(1, 1, 1, 0.65f)));
    }
    else if (l != Led::Off)
    {
        for (int i = 4; i >= 1; i--)
            dl->AddCircleFilled(pc, U(r + i * r * 0.55f), Col(col, 0.05f * (5 - i) * IlionTheme::shellGlow));
        dl->AddCircleFilled(pc, U(r), Col(col));
        dl->AddCircleFilled(P(c.x - r * 0.3f, c.y - r * 0.3f), U(r * 0.38f), Col(ImVec4(1, 1, 1, 0.55f)));
    }
    else
    {
        dl->AddCircleFilled(pc, U(r), Col(ImVec4(0.12f, 0.14f, 0.13f, 1.f)));
        dl->AddCircle(pc, U(r), Col(pal::Line), 0, 1.f);
    }
}

// Clean Olive in full has its small letters bigger; the figures and the brand stay as they are
static float Fs(float size) { return IlionTheme::letter == 1.0f || size >= 24.f ? size : (std::min)(size * IlionTheme::letter, 24.f); }
static float Fs(ImFont* f, float size) { return f == fUi ? Fs(size) : size; }

static void Text(ImFont* f, float size, ImVec2 p, const ImVec4& c, const char* t)
{
    ImGui::GetWindowDrawList()->AddText(f, U(Fs(f, size)), P(p.x, p.y - (Fs(f, size) - size) * 0.5f), Col(c), t);
}

// Size in units of the prototype
static ImVec2 Measure(ImFont* f, float size, const char* t)
{
    const ImVec2 px = f->CalcTextSizeA(U(Fs(f, size)), FLT_MAX, 0.f, t);
    return ImVec2(px.x / S, px.y / S);
}

// ILION 1.5.5: TOCHKA's logo and a link to canaldeene.com, centred between two edges of the top strip (units of the
// prototype). Without room for the sentence, smaller letters, then the
// name alone, then the logo alone; the tooltip says the rest. Returns its left edge.
// Reads the mouse over its own rectangle, as the SPUTNIK key: the notices area lies over this part of the strip
static float TochkaLink(float left, float right, float midY, float side, float size, const ImVec4& colour, const ImVec4& hoverColour)
{
    const char* full = Tr("Haven't seen TOCHKA?");
    const char* text = full;
    const auto fits = [&]() { return right - left >= side + 8 + Measure(fUi, size, text).x; };
    if (!fits())
        size -= 2.f;
    if (!fits())
    {
        text = "TOCHKA";
        size += 2.f;
    }
    const ImVec2 t = Measure(fUi, size, text);
    const bool sentence = fits();
    const float width = sentence ? side + 8 + t.x : side;
    if (right - left < width)
        return right;

    const ImVec2 a(left + (right - left - width) * 0.5f, midY - side * 0.5f), b(a.x + width, a.y + side);
    const ImRect box(P(a), P(b));
    const bool hov = ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows | ImGuiHoveredFlags_AllowWhenBlockedByActiveItem) &&
                     box.Contains(ImGui::GetIO().MousePos) && !ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId);

    IlionTochka::DrawLogo(ImGui::GetWindowDrawList(), P(a), P(a.x + side, b.y), hov ? 1.0f : 0.92f);
    if (sentence)
    {
        const ImVec2 tp(a.x + side + 8, midY - t.y * 0.5f);
        Text(fUi, size, tp, hov ? hoverColour : colour, text);
        if (hov)
            ImGui::GetWindowDrawList()->AddLine(P(tp.x, tp.y + t.y), P(tp.x + t.x, tp.y + t.y), Col(hoverColour), 1.f);
    }
    if (hov)
    {
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        ImGui::PushFont(fUi, U(16.f));
        if (sentence && text == full)
            ImGui::SetTooltip("%s", Tr("Opens canaldeene.com in your default browser"));
        else
            ImGui::SetTooltip("%s\n%s", full, Tr("Opens canaldeene.com in your default browser"));
        ImGui::PopFont();
        // Pressed and released on it without dragging: moving the window from here doesn't open the page
        if (ImGui::IsMouseReleased(ImGuiMouseButton_Left) && box.Contains(ImGui::GetIO().MouseClickedPos[0]) &&
            !ImGui::IsMouseDragPastThreshold(ImGuiMouseButton_Left))
            ImGui::GetPlatformIO().Platform_OpenInShellFn(ImGui::GetCurrentContext(), IlionTochka::kUrl);
    }
    return a.x;
}

// ILION v1.4.1: the driver of the primary GPU as its maker numbers it, read once from its display class key (read only):
// AMD's Adrenalin version (RadeonSoftwareVersion), NVIDIA's from DriverVersion (32.0.15.8157 -> 581.57), Intel's
// DriverVersion as it is. Empty when it can't be read
static std::string ReadDriverVersion(const GpuInformation& gpu)
{
    std::string result;
    HKEY classKey = nullptr;
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, L"SYSTEM\\CurrentControlSet\\Control\\Class\\{4d36e968-e325-11ce-bfc1-08002be10318}", 0,
                      KEY_READ, &classKey) != ERROR_SUCCESS)
        return result;

    wchar_t wanted[32] {};
    swprintf_s(wanted, L"ven_%04x&dev_%04x", (unsigned) gpu.vendorId, (unsigned) gpu.deviceId);

    const auto readText = [](HKEY key, const wchar_t* name) -> std::wstring
    {
        wchar_t value[256] {};
        DWORD size = sizeof(value);
        if (RegGetValueW(key, nullptr, name, RRF_RT_REG_SZ, nullptr, value, &size) != ERROR_SUCCESS)
            return {};
        return value;
    };

    for (DWORD i = 0; result.empty() && i < 64; i++)
    {
        wchar_t sub[16] {};
        DWORD subLength = ARRAYSIZE(sub);
        if (RegEnumKeyExW(classKey, i, sub, &subLength, nullptr, nullptr, nullptr, nullptr) != ERROR_SUCCESS)
            break;

        HKEY device = nullptr;
        if (RegOpenKeyExW(classKey, sub, 0, KEY_READ, &device) != ERROR_SUCCESS)
            continue;

        std::wstring match = readText(device, L"MatchingDeviceId");
        std::transform(match.begin(), match.end(), match.begin(), ::towlower);
        if (match.find(wanted) != std::wstring::npos)
        {
            const std::wstring radeon = gpu.vendorId == VendorId::AMD ? readText(device, L"RadeonSoftwareVersion") : std::wstring();
            const std::wstring version = readText(device, L"DriverVersion");
            if (!radeon.empty())
                result = wstring_to_string(radeon);
            else if (gpu.vendorId == VendorId::Nvidia && !version.empty())
            {
                std::wstring digits;
                for (const wchar_t c : version)
                {
                    if (iswdigit(c))
                        digits += c;
                }
                if (digits.size() >= 5)
                {
                    const std::wstring last = digits.substr(digits.size() - 5);
                    result = wstring_to_string(last.substr(0, 3) + L"." + last.substr(3));
                }
            }
            else
                result = wstring_to_string(version);
        }
        RegCloseKey(device);
    }

    RegCloseKey(classKey);
    return result;
}

// The GPU as the headers show it: its short name ("RX 7900 XTX"), its maker's colour and its driver. Read once
struct HeaderGpuInfo
{
    std::string name;
    ImVec4 colour;
    std::string driver;
};

static const HeaderGpuInfo& HeaderGpu()
{
    static HeaderGpuInfo info;
    static bool read = false;
    if (read)
        return info;
    read = true;

    const auto& gpu = IdentifyGpu::getPrimaryGpu();
    info.name = gpu.name;
    for (const char* prefix : { "AMD ", "Radeon ", "NVIDIA ", "GeForce ", "Intel(R) ", "Intel " })
    {
        if (info.name.rfind(prefix, 0) == 0)
            info.name.erase(0, strlen(prefix));
    }
    info.colour = gpu.vendorId == VendorId::AMD      ? IlionTheme::ShellPal::Red
                  : gpu.vendorId == VendorId::Nvidia ? ImVec4(0.46f, 0.73f, 0.0f, 1.f)
                  : gpu.vendorId == VendorId::Intel  ? IlionTheme::InfoBlue
                                                     : IlionTheme::ShellPal::Text;
    info.driver = ReadDriverVersion(gpu);
    return info;
}

// A run of header facts against rightX: groups of coloured pieces, a thin separator between groups. Returns the left
// edge it starts at; nothing is drawn when draw is false (to measure first)
using HeaderPiece = std::pair<std::string, ImVec4>;
static float HeaderFacts(ImFont* f, float size, float rightX, float y, float sepTop, float sepBottom,
                         const std::vector<std::vector<HeaderPiece>>& groups, bool draw)
{
    constexpr float gap = 22.f;
    float width = 0.f;
    int shown = 0;
    for (const auto& group : groups)
    {
        if (group.empty())
            continue;
        width += shown++ > 0 ? gap : 0.f;
        for (const auto& piece : group)
            width += Measure(f, size, piece.first.c_str()).x;
    }

    const float left = rightX - width;
    if (!draw)
        return left;

    float x = left;
    shown = 0;
    for (const auto& group : groups)
    {
        if (group.empty())
            continue;
        if (shown++ > 0)
        {
            ImGui::GetWindowDrawList()->AddLine(P(x + gap * 0.5f, sepTop), P(x + gap * 0.5f, sepBottom), Col(pal::Line), 1.f);
            x += gap;
        }
        for (const auto& piece : group)
        {
            Text(f, size, ImVec2(x, y), piece.second, piece.first.c_str());
            x += Measure(f, size, piece.first.c_str()).x;
        }
    }
    return left;
}

static void PanelRect(ImVec2 a, ImVec2 b, bool hi = false, const ImVec4* accent = nullptr)
{
    ImDrawList* dl = ImGui::GetWindowDrawList();
    if (Design())
    {
        dl->AddRectFilled(P(a), P(b), Col(hi ? pal::PanelHi : pal::Panel), IlionTheme::shellCardRound);
        return;
    }
    dl->AddRectFilled(P(a), P(b), Col(hi ? pal::PanelHi : pal::Panel), U(4.f));
    dl->AddRect(P(a), P(b), Col(accent ? *accent : pal::Line, accent ? 0.9f : 1.f), U(4.f), 0, accent ? U(1.5f) : 1.f);
}

// A key with a little relief and a lit edge; on = selected
static bool Button(const char* id, const char* label, ImVec2 size, bool on = false, const ImVec4& accent = pal::Green,
                   float fsize = 17.f)
{
    const ImVec2 p = Q(ImGui::GetCursorScreenPos());
    const bool pressed = ImGui::InvisibleButton(id, Sz(size.x, size.y));
    const bool hov = ImGui::IsItemHovered(), held = ImGui::IsItemActive();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 q(p.x + size.x, p.y + size.y);
    if (Design())
    {
        if (fsize == 17.f)
            fsize = 20.f;
        // The chosen one filled with the accent; the name centred, smaller only when it doesn't fit
        if (IlionTheme::White())
        {
            // Square, with a thin edge; the chosen one in black, and in orange the one that matters
            const bool main = &accent == &pal::Orange;
            const ImVec4 fill = main ? Mix(pal::Green, pal::Text, held ? 0.3f : hov ? 0.15f : 0.f) : on ? pal::Text : held ? pal::Field : hov ? pal::PanelHi : pal::Panel;
            dl->AddRectFilled(P(p), P(q), Col(fill), IlionTheme::shellRound);
            if (!main && !on)
                dl->AddRect(P(p), P(q), Col(hov ? pal::Text : pal::Dim), IlionTheme::shellRound, 0, 1.f);
            while (fsize > 13.f && Measure(fUi, fsize, label).x > size.x - 20)
                fsize -= 0.5f;
            const ImVec2 t = Measure(fUi, fsize, label);
            Text(fUi, fsize, ImVec2(p.x + (size.x - t.x) * 0.5f, p.y + (size.y - t.y) * 0.5f), main || on ? IlionTheme::OnAccent : pal::Text, label);
            return pressed;
        }
        const ImVec4 fill = on ? pal::Green : held ? Mix(pal::PanelHi, pal::Text, 0.1f) : hov ? pal::PanelHi : pal::Field;
        dl->AddRectFilled(P(p), P(q), Col(fill), IlionTheme::shellRound);
        while (fsize > 13.f && Measure(fUi, fsize, label).x > size.x - 20)
            fsize -= 0.5f;
        const ImVec2 t = Measure(fUi, fsize, label);
        dl->AddText(fUi, U(Fs(fsize)), P(p.x + (size.x - t.x) * 0.5f, p.y + (size.y - t.y) * 0.5f), Col(on ? IlionTheme::OnAccent : pal::Text), label);
        return pressed;
    }
    const ImVec4 top = on ? Mix(pal::Panel, accent, 0.22f) : (hov ? pal::PanelHi : ImVec4(0.07f, 0.082f, 0.075f, 1.f));
    const ImVec4 bot = Mix(top, ImVec4(0, 0, 0, 1), held ? 0.1f : 0.35f);
    dl->AddRectFilledMultiColor(P(p), P(q), Col(top), Col(top), Col(bot), Col(bot));
    if (on)
        for (int i = 3; i >= 1; i--)
            dl->AddRect(P(p.x - i, p.y - i), P(q.x + i, q.y + i), Col(accent, 0.06f * (4 - i) * IlionTheme::shellGlow), U(5.f), 0, 1.f);
    dl->AddRect(P(p), P(q), Col(on ? accent : (hov ? Mix(pal::Line, accent, 0.4f) : pal::Line)), U(4.f), 0,
                on ? U(1.6f) : 1.f);
    dl->AddLine(P(p.x + 2, p.y + 1), P(q.x - 2, p.y + 1), Col(ImVec4(1, 1, 1, on ? 0.10f : 0.05f)));
    while (IlionTheme::letter > 1.0f && fsize > 13.f && Measure(fUi, fsize, label).x > size.x - 12)
        fsize -= 0.5f;
    const ImVec2 ts = Measure(fUi, fsize, label);
    dl->AddText(fUi, U(Fs(fsize)), P(p.x + (size.x - ts.x) * 0.5f, p.y + (size.y - ts.y) * 0.5f), Col(on ? pal::Text : pal::Text2),
                label);
    return pressed;
}

// ILION 1.5: Save Settings with a short confirmation. The button just drawn gets its border lit for half a second:
// green when SaveIni wrote the file, red when it couldn't. Nothing moves, it only fades
static double saveFlashAt = -10.0;
static bool saveFlashOk = true;

static void SaveSettingsNow()
{
    saveFlashOk = Config::Instance()->SaveIni();
    saveFlashAt = ImGui::GetTime();
    if (saveFlashOk)
        IlionChanges::Saved();
}

static void DrawSaveFlash()
{
    const double t = ImGui::GetTime() - saveFlashAt;
    if (t < 0.0 || t > 0.6)
        return;
    const float fade = 1.0f - (float) (t / 0.6);
    const ImVec4 colour = saveFlashOk ? pal::Green : ImVec4(0.90f, 0.25f, 0.20f, 1.0f);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
    dl->AddRectFilled(a, b, Col(colour, 0.12f * fade), U(4.f));
    dl->AddRect(a, b, Col(colour, 0.9f * fade), U(4.f), 0, U(2.f));
}

// Style of the drop-down lists of the system, around BeginCombo
static void PushComboStyle()
{
    ImGui::PushFont(fUi, U(Fs(18.f)));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, Tone(Design() ? pal::Field : pal::Panel));
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, Tone(pal::PanelHi));
    ImGui::PushStyleColor(ImGuiCol_Border, Tone(pal::Line));
    ImGui::PushStyleColor(ImGuiCol_PopupBg, Tone(PopupTone()));
    ImGui::PushStyleColor(ImGuiCol_Header, Tone(Mix(pal::Panel, pal::Green, 0.25f)));
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, Tone(Mix(pal::Panel, pal::Green, 0.15f)));
    ImGui::PushStyleColor(ImGuiCol_Button, Tone(Design() ? pal::Field : Mix(pal::Panel, pal::Green, 0.10f)));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, Tone(Mix(pal::Panel, pal::Green, 0.22f)));
    ImGui::PushStyleColor(ImGuiCol_Text, Tone(pal::Text));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, Sz(14.f, 12.f));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, Design() ? 0.f : 1.f);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, Design() ? IlionTheme::shellRound : U(4.f));
}

static void PopComboStyle()
{
    ImGui::PopStyleVar(3);
    ImGui::PopStyleColor(9);
    ImGui::PopFont();
}

static void Label(const char* t, const ImVec4& c = pal::Text2, float size = 17.f)
{
    ImGui::PushFont(shellSputnik ? fBrand : fUi, U(shellSputnik ? size : Fs(size)));
    ImGui::TextColored(Tone(c), "%s", t);
    ImGui::PopFont();
}

// The provider's own badge (a monogram or a sign, no brand logos)
static void Badge(ImVec2 p, float s, const char* mono, const ImVec4& tint)
{
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(P(p), P(p.x + s, p.y + s), Col(Mix(Design() ? pal::Bg : ImVec4(0.03f, 0.035f, 0.033f, 1), tint, 0.10f)), Design() ? IlionTheme::shellRound : U(4.f));
    if (!Design())
        dl->AddRect(P(p), P(p.x + s, p.y + s), Col(tint, 0.55f), U(4.f), 0, U(1.2f));
    const ImVec2 c(p.x + s * 0.5f, p.y + s * 0.5f);
    const float th = U((std::max)(1.5f, s * 0.045f));
    const auto centred = [&](const char* t, float fs, float dy = 0.f)
    {
        const ImVec2 ts = Measure(fBrand, fs, t);
        dl->AddText(fBrand, U(fs), P(c.x - ts.x * 0.5f, c.y - ts.y * 0.5f + dy), Col(tint), t);
    };

    if (strcmp(mono, "F3") == 0) // FSR 3.1: a hexagon with "3.1"
    {
        ImVec2 h[6];
        for (int i = 0; i < 6; i++)
            h[i] = P(c.x + cosf(i * 1.0472f + 0.5236f) * s * 0.36f, c.y + sinf(i * 1.0472f + 0.5236f) * s * 0.36f);
        dl->AddPolyline(h, 6, Col(tint), ImDrawFlags_Closed, th);
        centred("3.1", s * 0.27f);
    }
    else if (strcmp(mono, "F2") == 0) // FSR 2: two rings with "2"
    {
        dl->AddCircle(P(c), U(s * 0.34f), Col(tint), 0, th);
        dl->AddCircle(P(c), U(s * 0.25f), Col(tint, 0.5f), 0, th * 0.7f);
        centred("2", s * 0.32f);
    }
    else if (strcmp(mono, "HX") == 0) // HelixSR: a double helix
    {
        for (int k = 0; k < 2; k++)
        {
            ImVec2 pts[24];
            for (int i = 0; i < 24; i++)
            {
                const float u = i / 23.f;
                pts[i] = P(c.x + sinf(u * 6.2832f * 1.25f + k * 3.1416f) * s * 0.22f, p.y + s * 0.16f + u * s * 0.68f);
            }
            dl->AddPolyline(pts, 24, Col(tint, k ? 0.6f : 1.f), 0, th);
        }
        for (int i = 1; i < 5; i++) // rungs
        {
            const float u = i / 5.f, y = p.y + s * 0.16f + u * s * 0.68f, x = sinf(u * 6.2832f * 1.25f) * s * 0.22f;
            dl->AddLine(P(c.x - x, y), P(c.x + x, y), Col(tint, 0.45f), th * 0.6f);
        }
    }
    else if (strcmp(mono, "XS") == 0) // XeSS: a cross with corner marks
    {
        const float r = s * 0.24f;
        dl->AddLine(P(c.x - r, c.y - r), P(c.x + r, c.y + r), Col(tint), th * 2.2f);
        dl->AddLine(P(c.x + r, c.y - r), P(c.x - r, c.y + r), Col(tint), th * 2.2f);
        const float m = s * 0.16f, l = s * 0.12f;
        dl->AddLine(P(p.x + m, p.y + m), P(p.x + m + l, p.y + m), Col(tint, 0.6f), th);
        dl->AddLine(P(p.x + m, p.y + m), P(p.x + m, p.y + m + l), Col(tint, 0.6f), th);
        dl->AddLine(P(p.x + s - m, p.y + s - m), P(p.x + s - m - l, p.y + s - m), Col(tint, 0.6f), th);
        dl->AddLine(P(p.x + s - m, p.y + s - m), P(p.x + s - m, p.y + s - m - l), Col(tint, 0.6f), th);
    }
    else
        centred(mono, s * 0.42f);
}

// Icons drawn by hand
static void Icon(int kind, ImVec2 c, float s, ImU32 col)
{
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float t = U(2.2f), h = s * 0.5f;
    const auto p = [&](float x, float y) { return P(c.x + x, c.y + y); };

    switch (kind)
    {
    case 0: // home: a house
        dl->AddLine(p(-h, -h * 0.05f), p(0, -h), col, t);
        dl->AddLine(p(0, -h), p(h, -h * 0.05f), col, t);
        dl->AddRect(p(-h * 0.72f, -h * 0.2f), p(h * 0.72f, h), col, U(2.f), 0, t);
        dl->AddRect(p(-h * 0.22f, h * 0.3f), p(h * 0.22f, h), col, U(1.f), 0, t);
        break;
    case 1: // upscaling: layers
        for (int i = 0; i < 3; i++)
        {
            const float y = -h * 0.55f + i * h * 0.5f;
            dl->AddQuad(p(0, y - h * 0.38f), p(h, y), p(0, y + h * 0.38f), p(-h, y), col, t);
        }
        break;
    case 2: // frame generation: frames
        dl->AddRect(p(-h, -h * 0.62f), p(h, h * 0.62f), col, U(3.f), 0, t);
        dl->AddRect(p(-h * 0.42f, -h * 0.28f), p(h * 0.42f, h * 0.28f), col, U(2.f), 0, t);
        for (int i = -1; i <= 1; i += 2)
            for (int j = -1; j <= 1; j += 2)
                dl->AddCircleFilled(p(i * h * 0.75f, j * h * 0.42f), U(1.6f), col);
        break;
    case 3: // latency: a pulse
    {
        ImVec2 pts[] = { p(-h, 0), p(-h * 0.45f, 0), p(-h * 0.2f, -h * 0.75f), p(h * 0.15f, h * 0.75f), p(h * 0.4f, -h * 0.2f),
                         p(h * 0.55f, 0), p(h, 0) };
        dl->AddPolyline(pts, 7, col, 0, t);
        break;
    }
    case 4: // enhancements: an eye
        dl->AddBezierQuadratic(p(-h, 0), p(0, -h * 1.15f), p(h, 0), col, t);
        dl->AddBezierQuadratic(p(-h, 0), p(0, h * 1.15f), p(h, 0), col, t);
        dl->AddCircle(p(0, 0), U(h * 0.3f), col, 0, t);
        break;
    case 5: // overlay: a monitor
        dl->AddRect(p(-h, -h * 0.75f), p(h, h * 0.4f), col, U(2.f), 0, t);
        dl->AddLine(p(0, h * 0.4f), p(0, h * 0.75f), col, t);
        dl->AddLine(p(-h * 0.45f, h * 0.78f), p(h * 0.45f, h * 0.78f), col, t);
        break;
    case 6: // personal: sliders
        for (int i = 0; i < 3; i++)
        {
            const float y = -h * 0.6f + i * h * 0.6f, k = (i == 1 ? h * 0.3f : -h * 0.35f);
            dl->AddLine(p(-h, y), p(h, y), col, t);
            dl->AddCircleFilled(p(k, y), U(3.6f), Col(pal::Bg));
            dl->AddCircle(p(k, y), U(3.6f), col, 0, t);
        }
        break;
    case 7: // help: a question mark
        dl->AddCircle(p(0, 0), U(h), col, 0, t);
        dl->AddBezierCubic(p(-h * 0.35f, -h * 0.25f), p(-h * 0.35f, -h * 0.75f), p(h * 0.4f, -h * 0.75f), p(h * 0.25f, -h * 0.15f),
                           col, t);
        dl->AddLine(p(h * 0.25f, -h * 0.15f), p(0, h * 0.15f), col, t);
        dl->AddCircleFilled(p(0, h * 0.5f), U(2.f), col);
        break;
    case 8: // info
        dl->AddCircle(p(0, 0), U(h), col, 0, t);
        dl->AddLine(p(0, -h * 0.05f), p(0, h * 0.5f), col, t);
        dl->AddCircleFilled(p(0, -h * 0.42f), U(2.f), col);
        break;
    case 9: // chevron
        dl->AddLine(p(-h * 0.25f, -h * 0.5f), p(h * 0.25f, 0), col, t);
        dl->AddLine(p(h * 0.25f, 0), p(-h * 0.25f, h * 0.5f), col, t);
        break;
    case 10: // gear
        dl->AddCircle(p(0, 0), U(h * 0.55f), col, 0, t);
        for (int i = 0; i < 8; i++)
        {
            const float a = i * 3.14159f / 4.f;
            dl->AddLine(p(cosf(a) * h * 0.6f, sinf(a) * h * 0.6f), p(cosf(a) * h, sinf(a) * h), col, t + U(1.f));
        }
        dl->AddCircle(p(0, 0), U(h * 0.22f), col, 0, t);
        break;
    case 11: // profiles: a card with a check
        dl->AddRect(p(-h * 0.8f, -h), p(h * 0.8f, h), col, U(3.f), 0, t);
        dl->AddLine(p(-h * 0.45f, -h * 0.5f), p(h * 0.45f, -h * 0.5f), col, t);
        dl->AddLine(p(-h * 0.45f, -h * 0.1f), p(h * 0.2f, -h * 0.1f), col, t);
        dl->AddLine(p(-h * 0.35f, h * 0.45f), p(-h * 0.08f, h * 0.7f), col, t);
        dl->AddLine(p(-h * 0.08f, h * 0.7f), p(h * 0.45f, h * 0.2f), col, t);
        break;
    case 12: // community: three people, the middle one in front
        dl->AddCircle(p(0, -h * 0.42f), h * 0.3f, col, 0, t);
        dl->AddBezierCubic(p(-h * 0.55f, h * 0.75f), p(-h * 0.5f, h * 0.05f), p(h * 0.5f, h * 0.05f), p(h * 0.55f, h * 0.75f), col, t);
        dl->AddCircle(p(-h * 0.72f, -h * 0.22f), h * 0.22f, col, 0, t);
        dl->AddCircle(p(h * 0.72f, -h * 0.22f), h * 0.22f, col, 0, t);
        dl->AddLine(p(-h * 1.0f, h * 0.55f), p(-h * 0.72f, h * 0.18f), col, t);
        dl->AddLine(p(h * 1.0f, h * 0.55f), p(h * 0.72f, h * 0.18f), col, t);
        break;
    }
}

// Status pill ("Loaded and active"...)
static void Pill(const char* text, Led l)
{
    const ImVec2 p = Q(ImGui::GetCursorScreenPos());
    const ImVec2 ts = Measure(fUi, 18.f, text);
    const ImVec2 q(p.x + ts.x + 46.f, p.y + 32.f);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec4 c = LedColor(l);
    dl->AddRectFilled(P(p), P(q), Col(Design() ? pal::Field : Mix(pal::Bg, c, 0.08f)), Design() ? U(16.f) : U(4.f));
    if (!Design())
        dl->AddRect(P(p), P(q), Col(c, 0.45f), U(4.f));
    LedAt(dl, ImVec2(p.x + 17.f, p.y + 16.f), 6.f, l);
    dl->AddText(fUi, U(Fs(18.f)), P(p.x + 32.f, p.y + 6.f - (Fs(18.f) - 18.f) * 0.5f), Col(c), text);
    ImGui::Dummy(Sz(q.x - p.x, q.y - p.y));
}

// A section that folds (advanced options, diagnostics)
static bool Fold(const char* id, const char* title, bool* open, int icon, float w)
{
    const ImVec2 p = Q(ImGui::GetCursorScreenPos());
    if (ImGui::InvisibleButton(id, Sz(w, 50.f)))
        *open = !*open;
    PanelRect(p, ImVec2(p.x + w, p.y + 50.f), ImGui::IsItemHovered());
    Icon(icon, ImVec2(p.x + 30.f, p.y + 25.f), 22.f, Col(pal::Text2));
    Text(fUi, 20.f, ImVec2(p.x + 60.f, p.y + 13.f), pal::Text, title);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 c(p.x + w - 28.f, p.y + 25.f);
    if (*open)
    {
        dl->AddLine(P(c.x - 6, c.y - 3), P(c.x, c.y + 3), Col(pal::Text2), U(2.f));
        dl->AddLine(P(c.x, c.y + 3), P(c.x + 6, c.y - 3), Col(pal::Text2), U(2.f));
    }
    else
        Icon(9, c, 22.f, Col(pal::Text2));
    return *open;
}

// The memory of the PC, read once a second. ullTotalPhys 0: not known
static const MEMORYSTATUSEX& SystemMemory()
{
    static ULONGLONG tick = 0;
    static MEMORYSTATUSEX memory {};
    if (GetTickCount64() - tick > 1000)
    {
        memory.dwLength = sizeof(memory);
        if (!GlobalMemoryStatusEx(&memory))
            memory.ullTotalPhys = 0;
        tick = GetTickCount64();
    }
    return memory;
}

// The implementations of an upscaling family inside an open combo. words: with the state of each one after its name
static void UpscalerVariantItems(const UpscalerCatalog& catalog, int family, bool words, ImFont* tipFont = nullptr)
{
    RaySignInList();
    for (const auto& v : catalog.variants)
    {
        if (v.family != family)
            continue;
        std::string label = v.name + D4rModelUse(v.preset);
        if (const char* word = StatusWord(v.status); words && *word != 0)
            label += StrFmt("  [%s]", Tr(word));
        label += "###" + (v.entry != nullptr ? wstring_to_string(v.entry->key) : v.isDefault ? std::string("default") : v.name);
        ImGui::BeginDisabled(!v.usable);
        if (ImGui::Selectable(label.c_str(), v.status.selected || v.status.active) && !(v.status.selected && v.status.loaded))
        {
            const bool d4r = v.entry != nullptr && v.entry->kind == IlionUpscalers::Kind::D4r;
            ChooseUpscalerVariant(v);
            // d4r is loaded when the game starts; everything else is created again while playing
            SetApplied(d4r && !State::Instance().dlssExternalBackend ? Apply::Restart : Apply::Reinit);
        }
        ImGui::EndDisabled();
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
        {
            if (tipFont != nullptr)
                ImGui::PushFont(tipFont, U(16.f));
            UpscalerVariantTip(v);
            if (tipFont != nullptr)
                ImGui::PopFont();
        }
    }
}

// The palette over the controls ILION already has, drawn inside the panels of the new interface
static void PushContentStyle()
{
    const ImVec4 frame = FieldTone();
    const float round = Design() ? IlionTheme::shellRound : U(4.f);
    const std::pair<ImGuiCol, ImVec4> colors[] = {
        { ImGuiCol_Text, pal::Text },
        { ImGuiCol_TextDisabled, pal::Text2 },
        { ImGuiCol_ChildBg, ImVec4(0, 0, 0, 0) },
        { ImGuiCol_FrameBg, frame },
        { ImGuiCol_FrameBgHovered, pal::PanelHi },
        { ImGuiCol_FrameBgActive, Mix(pal::Panel, pal::Green, 0.15f) },
        { ImGuiCol_Border, pal::Line },
        { ImGuiCol_Button, frame },
        { ImGuiCol_ButtonHovered, pal::PanelHi },
        { ImGuiCol_ButtonActive, Mix(pal::Panel, pal::Green, 0.22f) },
        { ImGuiCol_Header, Mix(pal::Panel, pal::Green, 0.18f) },
        { ImGuiCol_HeaderHovered, Mix(pal::Panel, pal::Green, 0.12f) },
        { ImGuiCol_HeaderActive, Mix(pal::Panel, pal::Green, 0.25f) },
        { ImGuiCol_CheckMark, pal::Green },
        { ImGuiCol_SliderGrab, pal::Green },
        { ImGuiCol_SliderGrabActive, Mix(pal::Green, ImVec4(1, 1, 1, 1), 0.3f) },
        { ImGuiCol_Separator, pal::Line },
        { ImGuiCol_PopupBg, PopupTone() },
        { ImGuiCol_ScrollbarBg, ImVec4(0, 0, 0, 0) },
        { ImGuiCol_ScrollbarGrab, pal::Line },
        { ImGuiCol_ScrollbarGrabHovered, Mix(pal::Line, pal::Green, 0.3f) },
        { ImGuiCol_PlotLines, pal::Green },
        { ImGuiCol_PlotHistogram, pal::Green },
        { ImGuiCol_TextSelectedBg, Mix(pal::Panel, pal::Green, 0.35f) },
    };

    for (const auto& [id, color] : colors)
        ImGui::PushStyleColor(id, Tone(color));
    // Frame of the control in focus (pad, keyboard): the new designs' own accent
    ImGui::PushStyleColor(ImGuiCol_NavCursor, Design() ? Tone(pal::Green) : ImGui::GetStyleColorVec4(ImGuiCol_NavCursor));

    // Sizes of the new interface: no small keys or cramped rows
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, Sz(10.f, 7.f));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, Sz(10.f, 7.f));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemInnerSpacing, Sz(8.f, 6.f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, Sz(14.f, 11.f));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, round);
    ImGui::PushStyleVar(ImGuiStyleVar_GrabRounding, round);
    ImGui::PushStyleVar(ImGuiStyleVar_GrabMinSize, U(14.f));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, round);
    ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, round);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, Design() ? 0.f : 1.f);
    ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarSize, U(10.f));
    ImGui::PushStyleVar(ImGuiStyleVar_IndentSpacing, U(18.f));
}

static void PopContentStyle()
{
    ImGui::PopStyleVar(12);
    ImGui::PopStyleColor(25);
}

// Area that scrolls inside a panel, without its own background
static bool BeginArea(const char* id, ImVec2 a, ImVec2 b)
{
    ImGui::SetCursorScreenPos(P(a));
    return ImGui::BeginChild(id, Sz(b.x - a.x, b.y - a.y), ImGuiChildFlags_NavFlattened);
}

// The state of the last change, for a few seconds: applied, the upscaler created again, or waiting for a restart
static void ApplyState(ImVec2 p, float wrapWidth = 0.0f)
{
    if (ImGui::GetTime() - lastApplyAt > 6.0)
        return;

    const char* t = lastApply == Apply::Hot      ? Lx("Applied while playing", "Aplicado en caliente", "Aplicado em tempo real",
                                                      "Применено на лету")
                    : lastApply == Apply::Reinit ? Lx("Applied: the upscaler is created again",
                                                      "Aplicado: reinicializando el escalador",
                                                      "Aplicado: reinicializando o upscaler",
                                                      "Применено: апскейлер создаётся заново")
                                                 : Lx("Saved: needs a restart of the game", "Pendiente: requiere reiniciar el juego",
                                                      "Pendente: requer reiniciar o jogo", "Сохранено: нужен перезапуск игры");
    const Led l = lastApply == Apply::Hot ? Led::Green : lastApply == Apply::Reinit ? Led::Yellow : Led::Orange;
    ImGui::SetCursorScreenPos(P(p));
    if (wrapWidth > 0.0f)
    {
        ImGui::PushFont(fUi, U(15.f));
        ImGui::PushStyleColor(ImGuiCol_Text, Col(lastApply == Apply::Hot ? pal::Green : pal::Yellow));
        ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + U(wrapWidth));
        ImGui::TextWrapped("%s", t);
        ImGui::PopTextWrapPos();
        ImGui::PopStyleColor();
        ImGui::PopFont();
    }
    else
        Pill(t, l);
}

// ---------------------------------------------------------------------------------------------------------------------
// Sections
// ---------------------------------------------------------------------------------------------------------------------
struct Section
{
    const char* caps[4]; // EN ES PT RU
    const char* name[4];
    const char* sub[4];
    const char* tabs[3]; // tabs of the menu shown in it, by their label
};

// clang-format off
static const Section kSections[] = {
    { { "HOME", "INICIO", "INÍCIO", "ГЛАВНАЯ" }, { "Home", "Inicio", "Início", "Главная" },
      { "Summary of the game and of ILION's modules", "Resumen del juego y de los módulos de ILION",
        "Resumo do jogo e dos módulos do ILION", "Сводка по игре и модулям ILION" }, {} },
    { { "UPSCALING", "ESCALADO", "ESCALA", "МАСШТАБ" }, { "Upscaling", "Escalado", "Escala", "Масштабирование" },
      { "Choose the upscaling technology and set its options", "Selecciona la tecnología de escalado y configura sus opciones",
        "Escolha a tecnologia de escala e ajuste suas opções", "Выберите технологию масштабирования и настройте её" },
      { "Upscaling" } },
    { { "FRAME GEN", "FRAME GEN", "FRAME GEN", "FRAME GEN" },
      { "Frame Generation", "Frame Generation", "Frame Generation", "Генерация кадров" },
      { "Frame generation: provider, input and multiplier", "Generación de fotogramas: proveedor, entrada y multiplicador",
        "Geração de quadros: provedor, entrada e multiplicador", "Генерация кадров: поставщик, вход и множитель" },
      { "Frame Gen", "External FG", "Anti-Ghosting" } },
    { { "LATENCY", "LATENCIA", "LATÊNCIA", "ЗАДЕРЖКА" }, { "Latency & FPS", "Latencia y FPS", "Latência e FPS", "Задержка и FPS" },
      { "Limiter, low latency, regulator and V-Sync", "Limitador, baja latencia, regulador y V-Sync",
        "Limitador, baixa latência, regulador e V-Sync", "Ограничитель, низкая задержка, регулятор и V-Sync" },
      { "Latency & FPS" } },
    { { "IMAGE", "MEJORAS", "MELHORIAS", "ГРАФИКА" },
      { "Graphics enhancements", "Mejoras gráficas", "Melhorias gráficas", "Улучшения графики" },
      { "Neural Rendering, ReShade and image adjustments", "Neural Rendering, ReShade y ajustes de imagen",
        "Neural Rendering, ReShade e ajustes de imagem", "Neural Rendering, ReShade и настройки изображения" },
      { "Neural Rendering", "Graphics" } },
    { { "OVERLAY", "OVERLAY", "OVERLAY", "ОВЕРЛЕЙ" }, { "Overlay", "Overlay", "Overlay", "Оверлей" },
      { "Performance overlay, sensors and benchmark", "Overlay de rendimiento, sensores y benchmark",
        "Overlay de desempenho, sensores e benchmark", "Оверлей производительности, датчики и бенчмарк" },
      { "Overlay", "Benchmark" } },
    { { "PERSONAL", "PERSONAL", "PESSOAL", "ЛИЧНОЕ" }, { "Personal", "Personal", "Pessoal", "Личное" },
      { "Theme, interface scale, menu and keys", "Tema, escala de la interfaz, menú y teclas", "Tema, escala da interface, menu e teclas",
        "Тема, масштаб интерфейса, меню и клавиши" },
      { "Custom", "Menu" } },
    { { "STATUS", "ESTADO", "ESTADO", "СОСТОЯНИЕ" },
      { "Status & compatibility", "Estado y compatibilidad", "Estado e compatibilidade", "Состояние и совместимость" },
      { "Read-only status, compatibility settings of the game and the log", "Estado de solo lectura, ajustes de compatibilidad del juego y registro",
        "Estado somente leitura, ajustes de compatibilidade do jogo e registro", "Состояние (только чтение), настройки совместимости и журнал" },
      { "Help / Status", "Compatibility" } },
    // ILION Perfiles (prototipo): appended, so every index above keeps its meaning; shown right after Home
    { { "PROFILES", "PERFILES", "PERFIS", "ПРОФИЛИ" }, { "Profiles", "Perfiles", "Perfis", "Профили" },
      { "Detect the game and hardware and apply a per-game profile (experimental)",
        "Detecta el juego y el hardware y aplica un perfil por juego (experimental)",
        "Detecta o jogo e o hardware e aplica um perfil por jogo (experimental)",
        "Определение игры и оборудования, профиль для игры (эксперимент)" },
      { "Profiles" } },
    // ILION Comunidad: its own module in the Full presentation only (Compact leaves it out of its tabs)
    { { "COMMUNITY", "COMUNIDAD", "COMUNIDADE", "СООБЩЕСТВО" },
      { "ILION Community", "Comunidad ILION", "Comunidade ILION", "Сообщество ILION" },
      { "Profiles shared by ILION users: ranking, explore and your contributions",
        "Perfiles compartidos por usuarios de ILION: clasificación, explorar y tus aportes",
        "Perfis compartilhados por usuários do ILION: ranking, explorar e suas contribuições",
        "Профили пользователей ILION: рейтинг, обзор и ваши публикации" },
      { "Community" } },
    { { "GPU TUNING", "AJUSTE GPU", "AJUSTE GPU", "НАСТРОЙКА GPU" },
      { "GPU Tuning", "AJUSTE GPU", "AJUSTE GPU", "Настройка GPU" },
      { "AMD GPU tuning", "Ajustes de GPU AMD", "Ajustes de GPU AMD", "Настройки AMD GPU" },
      {} },
};
// clang-format on

constexpr int kSectionCount = (int) std::size(kSections);
constexpr int kProfilesSection = 8;
constexpr int kCommunitySection = 9; // Full presentation only
constexpr int kGpuTuningSection = 10;
// The order of the modules in the sidebar and in Compact's tabs (Compact skips the community)
static const int kNavOrder[] = { 0, kProfilesSection, kCommunitySection, 1, 2, 3, 4, 5, 6, 7 };
static_assert(std::size(kNavOrder) + 1 == kSectionCount);
// Full presentation sidebar: the core technologies first, then PERFILES and COMUNIDAD as complementary tools (Compact keeps kNavOrder)
static const int kFullNavOrder[] = { 0, 1, 2, 3, 4, kProfilesSection, kCommunitySection, 5, 6, 7, kGpuTuningSection };
static_assert(std::size(kFullNavOrder) == kSectionCount);

// The icon of a section (Profiles draws its own, kind 11)
static int IconOf(int sectionIndex) { return sectionIndex == kProfilesSection ? 11 : sectionIndex == kCommunitySection ? 12 : sectionIndex == kGpuTuningSection ? 10 : sectionIndex; }

static int LangIndex()
{
    switch (Ilion::CurrentLang())
    {
    case Ilion::Lang::ES:
        return 1;
    case Ilion::Lang::PT:
        return 2;
    case Ilion::Lang::RU:
        return 3;
    default:
        return 0;
    }
}

static int section = 0;
static bool fgTileKey = false; // Home: the multiplier's block has the key that turns the frame generation on and off
static int fgTilePart = 3; // RenderFgQuickControls in the pages of the new designs: 1 the switch, 2 the multiplier

// A block whose control can't be used now: the same field, dimmed, so the page keeps its grid
static void TileUnavailable(const char* why = nullptr)
{
    ImGui::BeginDisabled();
    if (IlionTheme::BeginCombo("##TileUnavailable", why != nullptr ? why : Lx("Not available now", "No disponible ahora", "Indisponível agora", "Сейчас недоступно")))
        ImGui::EndCombo();
    ImGui::EndDisabled();
}

// The state of FG in words, for the boxes of the Industrial pages: filled by RenderFgQuickControls with fgQuickPart 3
struct FgStateWords
{
    std::string chosen, loaded, active, streamline;
    bool same = true;
    Led led = Led::Off;
};
static FgStateWords fgWords;
static int fgQuickPart = 0; // RenderFgQuickControls: 0 everything, SPUTNIK's 1 multiplier and switch and 2 states, 3 only the words
static int subTab[kSectionCount] = {};
static int upFamily = -1;      // family shown in the upscaling panel
static int upFilter = 0;       // filter of the catalogue
static bool upAdvanced = false; // folds of the upscaling panel

// Family of the selector: badge, colour, where it comes from, filter of the catalogue (1 AMD, 2 NVIDIA, 3 Intel, 4 community)
struct FamilyLook
{
    const char* badge;
    ImVec4 tint;
    const char* subtitle;
    int filter;
};

static FamilyLook LookOf(int family)
{
    switch (family)
    {
    case FamFsr4:
        return { "F4", pal::Red, "AMD FidelityFX", 1 };
    case FamFsr31:
        return { "F3", pal::Orange, "AMD FidelityFX 3", 1 };
    case FamFsr2:
        return { "F2", ImVec4(0.80f, 0.30f, 0.42f, 1.f), "AMD FidelityFX 2", 1 };
    case FamXess:
        return { "XS", ImVec4(0.30f, 0.55f, 1.f, 1.f), "Intel Xe Super Sampling", 3 };
    case FamDlss4:
        return { "DL", ImVec4(0.46f, 0.80f, 0.20f, 1.f), "NVIDIA Deep Learning", 2 };
    case FamHelix:
        return { "HX", ImVec4(0.20f, 0.92f, 0.78f, 1.f), "lonewolf0622", 4 };
    default:
        return { "FX", pal::Text2, "FidelityFX API", 1 };
    }
}

// Best state of the upscalers of one family: 3 runs, 2 loaded, 1 chosen, 0 none
static int FamilyRank(const UpscalerCatalog& catalog, int family, const UpscalerVariant** best = nullptr)
{
    int rank = 0;
    for (const auto& v : catalog.variants)
    {
        if (v.family != family)
            continue;
        const int value = v.status.active ? 3 : v.status.loaded ? 2 : v.status.selected ? 1 : 0;
        if (best != nullptr && (*best == nullptr || value > rank))
            *best = &v;
        rank = (std::max)(rank, value);
    }
    return rank;
}

static void ShellLedAt(ImDrawList* dl, ImVec2 c, float r, Led l)
{
    IlionTheme::ShellLed(dl, c, r, Tone(LedColor(l)), l != Led::Off);
}

static Led LedOfRank(int rank) { return rank == 3 ? Led::Green : rank == 2 ? Led::Yellow : rank == 1 ? Led::Orange : Led::Off; }

// Scale of the window: the approved size (1600 x 1000) on a 1440p screen, larger in proportion above it, a larger share of
// a smaller screen; Menu Scale of the ini, when set, changes it in the same proportion as the classic menu
static float ScaleFor(const ImGuiIO& io, decltype(Config::Instance()) config)
{
    const float h = io.DisplaySize.y > 0 ? io.DisplaySize.y : 1080.0f;
    const float w = io.DisplaySize.x > 0 ? io.DisplaySize.x : 1920.0f;
    const float share = std::clamp(0.85f - (h - 1080.0f) / 360.0f * 0.15f, 0.70f, 0.85f);
    float s = (std::min)(h * share / 1000.0f, w * 0.92f / W);

    if (config->MenuScale.has_value())
    {
        const float automatic = std::clamp(std::round((float) ((int) (h / 108.0f)) / 10.0f * 10.0f) / 10.0f, 0.5f, 2.0f);
        s *= config->MenuScale.value() / automatic;
    }

    return std::clamp((std::min)({ s, h * 0.97f / H, w * 0.98f / W }), 0.4f, 3.0f);
}
} // namespace IlionShell

// ---------------------------------------------------------------------------------------------------------------------
// ILION Advisor (misc/IlionAdvisor.h): its texts, its hold and the facts it is given
// ---------------------------------------------------------------------------------------------------------------------
namespace IlionShell
{
using IlionAdvisor::Note;

static const char* NoteText(Note n)
{
    switch (n)
    {
    case Note::NativeMeetsTarget:
        return Lx("Measured at native resolution: the FPS reach the target of your screen.", "Medido en resolución nativa: los FPS alcanzan el objetivo de tu pantalla.",
                  "Medido em resolução nativa: os FPS alcançam o alvo da tela.", "Измерено в нативном разрешении: FPS достигают цели экрана.");
    case Note::NativeBelowTarget:
        return Lx("Measured at native resolution: the FPS stay below the target of your screen.", "Medido en resolución nativa: los FPS quedan por debajo del objetivo de tu pantalla.",
                  "Medido em resolução nativa: os FPS ficam abaixo do alvo da tela.", "Измерено в нативном разрешении: FPS ниже цели экрана.");
    case Note::NativeUnknownScaled:
        return Lx("An upscaler runs: these FPS are those of this setting, native performance is unknown.", "Hay un escalador activo: estos FPS son de esta configuración, el rendimiento nativo es desconocido.",
                  "Há um upscaler ativo: estes FPS são desta configuração, o nativo é desconhecido.", "Работает апскейлер: эти FPS — этой настройки, нативная производительность неизвестна.");
    case Note::NoStableSamples:
        return Lx("No stable FPS yet (loading, pause or the menu just opened).", "Aún no hay FPS estables (carga, pausa o menú recién abierto).",
                  "Ainda não há FPS estáveis (carregamento, pausa ou menu recém-aberto).", "Ещё нет стабильных FPS (загрузка, пауза или меню только открыто).");
    case Note::PrudentByResolution:
        return Lx("Prudent start chosen by the output resolution.", "Inicio prudente elegido por la resolución de salida.",
                  "Início prudente escolhido pela resolução de saída.", "Осторожный старт по выходному разрешению.");
    case Note::ObservedHigh:
        return Lx("The FPS are well above the target: a higher quality mode has room.", "Los FPS superan bastante el objetivo: hay margen para un modo de más calidad.",
                  "Os FPS superam bem o alvo: há margem para um modo de mais qualidade.", "FPS заметно выше цели: есть запас для более качественного режима.");
    case Note::ObservedLow:
        return Lx("The FPS stay below the target: a faster mode would help.", "Los FPS quedan por debajo del objetivo: ayudaría un modo más rápido.",
                  "Os FPS ficam abaixo do alvo: um modo mais rápido ajudaria.", "FPS ниже цели: поможет более быстрый режим.");
    case Note::PreferredForArch:
        return Lx("Usable here and the first choice for this GPU's architecture (rule, not a measurement).", "Utilizable aquí y primera opción para la arquitectura de esta GPU (regla, no medición).",
                  "Utilizável aqui e primeira opção para a arquitetura desta GPU (regra, não medição).", "Доступно и первое для архитектуры этой GPU (правило, не измерение).");
    case Note::OnlyUsableFamily:
        return Lx("The only upscaler usable here.", "El único escalador utilizable aquí.", "O único upscaler utilizável aqui.", "Единственный доступный апскейлер.");
    case Note::NoUsableUpscaler:
        return Lx("No upscaler of ILION is usable in this game.", "Ningún escalador de ILION es utilizable en este juego.",
                  "Nenhum upscaler do ILION é utilizável neste jogo.", "В этой игре нет доступных апскейлеров ILION.");
    case Note::Fsr4Int8Cost:
        return Lx("RDNA 3 runs FSR 4 through INT8 builds: better image, higher cost than FSR 3.1.", "RDNA 3 ejecuta FSR 4 con versiones INT8: mejor imagen, más coste que FSR 3.1.",
                  "RDNA 3 executa FSR 4 com versões INT8: imagem melhor, custo maior que FSR 3.1.", "RDNA 3 запускает FSR 4 через INT8: лучше картинка, дороже FSR 3.1.");
    case Note::FgNotEvaluated:
        return Lx("FG options not worked out yet in this session (open Frame Generation once).", "Opciones de FG aún no evaluadas en esta sesión (abre Frame Generation una vez).",
                  "Opções de FG ainda não avaliadas nesta sessão (abra Frame Generation uma vez).", "Опции FG ещё не оценены (откройте Frame Generation).");
    case Note::FgNoOutput:
        return Lx("No FG output of OptiScaler is usable here.", "Ninguna salida de FG de OptiScaler es utilizable aquí.",
                  "Nenhuma saída de FG do OptiScaler é utilizável aqui.", "Нет доступного выхода FG OptiScaler.");
    case Note::FgNoBase:
        return Lx("The real (base) FPS are unknown: FG can't be judged yet.", "Los FPS reales (base) son desconocidos: aún no se puede valorar la FG.",
                  "Os FPS reais (base) são desconhecidos: a FG ainda não pode ser avaliada.", "Реальные (базовые) FPS неизвестны: FG оценить нельзя.");
    case Note::FgBaseTooLow:
        return Lx("Base under 45 FPS: generated frames would add too much latency.", "Base por debajo de 45 FPS: los fotogramas generados añadirían demasiada latencia.",
                  "Base abaixo de 45 FPS: os quadros gerados adicionariam latência demais.", "База ниже 45 FPS: сгенерированные кадры дадут слишком большую задержку.");
    case Note::FgBaseBelow60:
        return Lx("Base between 45 and 60 FPS: FG off as a prudent start (latency).", "Base entre 45 y 60 FPS: FG desactivada como inicio prudente (latencia).",
                  "Base entre 45 e 60 FPS: FG desligada como início prudente (latência).", "База 45–60 FPS: FG выключена для осторожного старта (задержка).");
    case Note::FgBaseOk:
        return Lx("Base of 60 FPS or more: FG can add smoothness with acceptable latency.", "Base de 60 FPS o más: la FG puede añadir fluidez con una latencia aceptable.",
                  "Base de 60 FPS ou mais: a FG pode dar fluidez com latência aceitável.", "База от 60 FPS: FG добавит плавность при приемлемой задержке.");
    case Note::FgCappedByOutput:
        return Lx("Multiplier limited to what this FG output can generate.", "Multiplicador limitado a lo que esta salida de FG puede generar.",
                  "Multiplicador limitado ao que esta saída de FG pode gerar.", "Множитель ограничен возможностями этого выхода FG.");
    case Note::FgCappedByRefresh:
        return Lx("Multiplier lowered: more frames would pass the refresh rate of the screen (reference only).", "Multiplicador reducido: más fotogramas superarían la frecuencia de la pantalla (solo referencia).",
                  "Multiplicador reduzido: mais quadros passariam a frequência da tela (só referência).", "Множитель снижен: больше кадров превысит частоту экрана (ориентир).");
    case Note::FgCappedEstimatedBase:
        return Lx("Base FPS estimated (presented / multiplier): no more than x2 is suggested.", "FPS base estimados (presentados / multiplicador): no se sugiere más de x2.",
                  "FPS base estimados (apresentados / multiplicador): não se sugere mais que x2.", "База оценена (показано / множитель): не более x2.");
    case Note::FgUnstable:
        return Lx("Unsteady frame times: a higher multiplier would show it more.", "Tiempos de fotograma irregulares: un multiplicador mayor lo haría más visible.",
                  "Tempos de quadro irregulares: um multiplicador maior deixaria mais visível.", "Неровное время кадра: больший множитель это усилит.");
    case Note::FgMaxUnknown:
        return Lx("The output's maximum is known once it is loaded: x2 until then.", "El máximo de la salida se conoce al cargarla: x2 hasta entonces.",
                  "O máximo da saída é conhecido ao carregá-la: x2 até lá.", "Максимум выхода известен после загрузки: до тех пор x2.");
    case Note::FgRefreshUnknown:
        return Lx("Refresh rate of the screen unknown.", "Frecuencia de la pantalla desconocida.", "Frequência da tela desconhecida.", "Частота экрана неизвестна.");
    case Note::NrNotSupported:
        return Lx("Neural Rendering can't run on this GPU.", "Neural Rendering no puede ejecutarse en esta GPU.", "Neural Rendering não roda nesta GPU.",
                  "Neural Rendering не работает на этой GPU.");
    case Note::NrNotReady:
        return Lx("No NR runtime ready, or a restart is pending.", "Ningún motor NR listo, o hay un reinicio pendiente.", "Nenhum motor NR pronto, ou reinício pendente.",
                  "Нет готового движка NR или ожидается перезапуск.");
    case Note::NrNoBase:
        return Lx("Base FPS unknown: NR can't be judged yet.", "FPS base desconocidos: aún no se puede valorar NR.", "FPS base desconhecidos: NR ainda não pode ser avaliado.",
                  "База FPS неизвестна: NR оценить нельзя.");
    case Note::NrHeadroom:
        return Lx("Base of 75 FPS or more: there is room for the model's cost.", "Base de 75 FPS o más: hay margen para el coste del modelo.",
                  "Base de 75 FPS ou mais: há margem para o custo do modelo.", "База от 75 FPS: есть запас на стоимость модели.");
    case Note::NrNoHeadroom:
        return Lx("Base under 75 FPS: the model's cost would be felt.", "Base por debajo de 75 FPS: el coste del modelo se notaría.",
                  "Base abaixo de 75 FPS: o custo do modelo seria sentido.", "База ниже 75 FPS: стоимость модели будет заметна.");
    case Note::LatencyAutomatic:
        return Lx("Intelligent activation picks the compatible technology (Reflex, Anti-Lag 2, XeLL, LatencyFleX).",
                  "La activación inteligente elige la tecnología compatible (Reflex, Anti-Lag 2, XeLL, LatencyFleX).",
                  "A ativação inteligente escolhe a tecnologia compatível (Reflex, Anti-Lag 2, XeLL, LatencyFleX).",
                  "Умная активация выбирает совместимую технологию (Reflex, Anti-Lag 2, XeLL, LatencyFleX).");
    case Note::LatencyXeFgUsesXeLL:
        return Lx("With XeFG, XeLL owns latency (Reflex is not used).", "Con XeFG, la latencia la lleva XeLL (Reflex no se usa).",
                  "Com XeFG, a latência é do XeLL (Reflex não é usado).", "С XeFG задержкой управляет XeLL (Reflex не используется).");
    }
    return "";
}

static bool NoteIsWarning(Note n)
{
    return n == Note::Fsr4Int8Cost || n == Note::FgUnstable || n == Note::FgCappedEstimatedBase || n == Note::FgMaxUnknown ||
           n == Note::FgRefreshUnknown || n == Note::NoStableSamples || n == Note::FgNotEvaluated || n == Note::NativeUnknownScaled;
}

static const char* QualityText(IlionAdvisor::Quality q)
{
    switch (q)
    {
    case IlionAdvisor::Quality::NativeAA:
        return Lx("Native AA", "AA nativo", "AA nativo", "Нативный AA");
    case IlionAdvisor::Quality::Quality:
        return Lx("Quality", "Calidad", "Qualidade", "Качество");
    case IlionAdvisor::Quality::Balanced:
        return Lx("Balanced", "Equilibrado", "Equilibrado", "Баланс");
    default:
        return Lx("Performance", "Rendimiento", "Desempenho", "Производительность");
    }
}

static const char* LevelText(IlionAdvisor::Level l)
{
    return l == IlionAdvisor::Level::Verified ? Lx("verified", "verificado", "verificado", "проверено")
           : l == IlionAdvisor::Level::Estimate ? Lx("estimate", "estimación", "estimativa", "оценка")
                                                : Lx("insufficient data", "datos insuficientes", "dados insuficientes", "мало данных");
}

static ImVec4 LevelColour(IlionAdvisor::Level l)
{
    return l == IlionAdvisor::Level::Verified ? pal::Green : l == IlionAdvisor::Level::Estimate ? pal::Yellow : pal::Orange;
}

static const char* FgOutName(int o)
{
    return o == IlionAdvisor::XeFG ? "XeFG" : o == IlionAdvisor::FsrFG ? "FSR FG" : o == IlionAdvisor::Dlssg ? "DLSSG" : "-";
}

// Refresh rate of the monitor that shows the game, read again only when the window moves to another monitor
static double RefreshHz(HWND window)
{
    static HMONITOR lastMonitor = nullptr;
    static double lastHz = 0.0;
    HMONITOR monitor = window != nullptr ? MonitorFromWindow(window, MONITOR_DEFAULTTONEAREST) : nullptr;
    if (monitor == nullptr)
        return 0.0;
    if (monitor != lastMonitor)
    {
        lastMonitor = monitor;
        lastHz = 0.0;
        MONITORINFOEXW info {};
        info.cbSize = sizeof(info);
        if (GetMonitorInfoW(monitor, &info))
        {
            DEVMODEW mode {};
            mode.dmSize = sizeof(mode);
            if (EnumDisplaySettingsW(info.szDevice, ENUM_CURRENT_SETTINGS, &mode) && mode.dmDisplayFrequency > 1)
                lastHz = (double) mode.dmDisplayFrequency;
        }
    }
    return lastHz;
}

// The suggestion shown and the one waiting to hold for kHoldSeconds
static IlionAdvisor::Advice advShown;
static bool advHasShown = false;
static int advPending = -1;
static double advPendingSince = 0.0;
static double advLastRun = -10.0;
static IlionAdvisor::Facts advFacts;
} // namespace IlionShell

// ILION AL DÍA + ILION TERMINAL: the box of Home that ILION Advisor used
#include "ilion_gpu_tuning.inl"
#include "ilion_home_panel.inl"

// ILION dev.60: FG on/off, the multiplier of the loaded output and what is chosen, loaded and active. The same in Home
// and next to the selection of the Frame Gen module; on/off is the FG key's own function
void MenuCommon::RenderFgQuickControls(RenderMenuContext& ctx)
{
    using namespace IlionShell;
    auto& state = ctx.state;
    auto config = ctx.config;
    auto fg = state.CurrentFG();
    const bool running = fg != nullptr && fg->IsActive() && !fg->IsPaused();

    // ILION: who generates and how sure it is (IlionDynamicMfg): ILION's own output, or the game's DLSSG through a
    // replacement such as DLSS Enabler (NvngxFG: no output of ILION, so currentFG stays empty)
    const auto fgStatus = IlionDynamicMfg::Get();
    const bool externalFg = fgStatus.provider == IlionDynamicMfg::Provider::DlssgGame && state.activeFgOutput == FGOutput::NoFG;

    // On / off, the FG key's own function. For the game's DLSSG (external) it turns that DLSSG off / back to the
    // game's own choice through Streamline, as "Override DLSSG Ratio" does
    const bool externalOn = fgStatus.gen == IlionDynamicMfg::Gen::Detected || fgStatus.gen == IlionDynamicMfg::Gen::Confirmed;
    const auto drawSwitch = [&](const char* label)
    {
        if (externalFg)
        {
            bool on = externalOn;
            ImGui::BeginDisabled(!StreamlineHooks::isDlssgHooked());
            if (IlionTheme::Checkbox(label, &on))
                TurnGameDlssg(on);
            ImGui::EndDisabled();
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
                WrappedTooltip("%s", Lx("The game's DLSSG generates (external FG): off asks Streamline for no frame generation, on gives your multiplier back, or the game's choice.",
                                        "La FG la genera el DLSSG del juego (FG externa): apagar pide a Streamline que no genere; encender devuelve tu multiplicador, o la elección del juego.",
                                        "O DLSSG do jogo gera (FG externa): desligar pede ao Streamline que não gere; ligar devolve seu multiplicador, ou a escolha do jogo.",
                                        "Кадры генерирует DLSSG игры (внешняя FG): выкл. — Streamline не генерирует, вкл. — снова ваш множитель или выбор игры."));
            return;
        }

        bool on = config->IsFGEnabled();
        ImGui::BeginDisabled(!CanToggleFrameGeneration(state));
        if (IlionTheme::Checkbox(label, &on))
            ToggleFrameGeneration(state, config);
        ImGui::EndDisabled();
    };

    // Multiplier: only with an output loaded, up to what it can generate
    const char* multiplierNote = Lx("Multiplier: once an FG output is loaded", "Multiplicador: con una salida de FG cargada",
                                    "Multiplicador: com uma saída de FG carregada", "Множитель: после загрузки выхода FG");
    const auto drawMultiplier = [&](float width, const char* label)
    {
        if (fg != nullptr && (state.activeFgOutput == FGOutput::XeFG || state.activeFgOutput == FGOutput::DLSSG ||
                              state.activeFgOutput == FGOutput::FSRFG || FlipMeterFG_Dx12::OwnGenerator()))
        {
            ImGui::SetNextItemWidth(width);
            if (state.activeFgOutput == FGOutput::XeFG)
                RenderFGModeCombo(ctx, label, fg->GetMaxInterpolationCount(), &config->FGXeFGInterpolationCount);
            else if (state.activeFgOutput == FGOutput::DLSSG)
                RenderFGModeCombo(ctx, label, fg->GetMaxInterpolationCount(), &config->FGDLSSGInterpolationCount);
            else if (state.activeFgOutput == FGOutput::Orbita)
                RenderFGModeCombo(ctx, label, Orbita::kMaxFrames, &config->OrbitaFrames);
            else
                RenderFGModeCombo(ctx, label, 1, nullptr);
        }
        else if (externalFg)
        {
            // The game's DLSSG (DLSS Enabler...): its multiplier is the "Override DLSSG Ratio" setting (Game = the
            // game's own choice)
            const int limit = IlionDynamicMfg::MaxCountLimit();
            const bool overridden = config->FGDLSSGOverrideInterpolationCount.has_value() &&
                                    config->FGDLSSGOverrideInterpolationCount.value() > 0;
            // The one chosen always, and the one counted beside it when it is another: showing only what was generated looked
            // like the choice changed by itself
            const bool kept = !overridden && config->FGDLSSGOverrideInterpolationCount.has_value() && gameDlssgBefore.has_value(); // off: the one that comes back
            const std::string chosenTimes = kept ? StrFmt("%dX", gameDlssgBefore.value() + 1)
                                                 : IlionDynamicMfg::BackendDynamic() ? std::string(Lx("Dynamic", "Dinámico", "Dinâmico", "Динамический"))
                                                 : overridden ? StrFmt("%dX", (limit > 0 ? (std::min)(config->FGDLSSGOverrideInterpolationCount.value(), limit)
                                                                                  : config->FGDLSSGOverrideInterpolationCount.value()) + 1)
                                                       : std::string(Lx("Game", "Juego", "Jogo", "Игра"));
            const std::string counted = fgStatus.backendError ? std::string() : IlionDynamicMfg::Times(fgStatus);
            // A tenth up or down is the count of a moment: the panel beside says it, the list doesn't blink with it
            const bool near_ = !counted.empty() && overridden && std::fabs(std::atof(counted.c_str()) - std::atof(chosenTimes.c_str())) < 0.25;
            const std::string preview = chosenTimes + (counted.empty() || kept || (near_ && !IlionDynamicMfg::BackendDynamic()) || counted + "X" == chosenTimes ? std::string()
                                                         : overridden && !IlionDynamicMfg::BackendDynamic() ? StrFmt(Lx("  ·  %sX arrive", "  ·  llegan %sX", "  ·  chegam %sX", "  ·  доходит %sX"), counted.c_str())
                                                                      : StrFmt("  ·  %sX", counted.c_str()));
            ImGui::SetNextItemWidth(width);
            ImGui::BeginDisabled(limit < 1);
            if (IlionTheme::BeginCombo(label, preview.c_str()))
            {
                if (ImGui::Selectable(Lx("Game", "Juego", "Jogo", "Игра"), !overridden))
                {
                    config->FGDLSSGOverrideInterpolationCount.reset();
                    StreamlineHooks::requestDlssgOptionsUpdate("multiplier: game's choice");
                }
                // ILION v1.3.1 RC3: whether each count is the one set, read from the setting itself for every item.
                // "Game" above may have just emptied it in this same frame: the "overridden" taken before the list
                // was stale, and value() of the empty optional threw std::bad_optional_access on the present thread
                // of sl.dlss_g, which ended the game (abort, "2X" -> "Game" with DLSS Enabler)
                const auto& overrideCount = config->FGDLSSGOverrideInterpolationCount;
                for (int count = 1; count <= limit; ++count)
                    if (ImGui::Selectable(StrFmt("%dX", count + 1).c_str(),
                                          overrideCount.has_value() && overrideCount.value() == count))
                        IlionDynamicMfg::SetMaxCount(count);
                if (limit >= 1 && limit < state.dlssgMfgMax.value_or(0))
                    ImGui::TextDisabled("%s", StrFmt(Lx("%dX is the most this FG makes", "%dX es lo máximo de esta FG",
                                                        "%dX é o máximo desta FG", "%dX: максимум этой FG"),
                                                     limit + 1)
                                                  .c_str());
                ImGui::EndCombo();
            }
            ImGui::EndDisabled();
        }
        else
        {
            ImGui::AlignTextToFramePadding();
            ImGui::TextDisabled("%s", multiplierNote);
        }
    };

    // The pages of the new designs: the switch (1) and the multiplier (2), each in its block
    if (IlionTheme::Tiles::page.on)
    {
        if (fgTilePart & 1)
        {
            IlionTheme::Tiles::Name("Frame Generation");
            drawSwitch("##FgTileSwitch");
        }
        if (fgTilePart & 2)
        {
            IlionTheme::Tiles::Name(Lx("Multiplier", "Multiplicador", "Multiplicador", "Множитель"));
            IlionTheme::Tiles::page.tinted = fgStatus.multiplier > 1 && !fgStatus.backendError && !fgStatus.notPresented &&
                                             (fgStatus.gen == IlionDynamicMfg::Gen::Confirmed || fgStatus.gen == IlionDynamicMfg::Gen::Detected);
            IlionTheme::Tiles::page.tint = Tone(IlionTheme::MultiplierTone(fgStatus.multiplier));
            // Home has no switch of its own: the key beside the name turns the frame generation on and off, where it can be
            const bool canTurn = fgTileKey && (externalFg ? StreamlineHooks::isDlssgHooked() : CanToggleFrameGeneration(state));
            const bool isOn = externalFg ? externalOn : config->IsFGEnabled();
            const char* keyText = isOn ? Lx("On", "Activa", "Ligada", "Вкл.") : Lx("Off", "Apagada", "Desligada", "Выкл.");
            if (canTurn)
                IlionTheme::Tiles::page.corner = keyText;
            if (externalFg || (fg != nullptr && (state.activeFgOutput == FGOutput::XeFG || state.activeFgOutput == FGOutput::DLSSG ||
                                                 state.activeFgOutput == FGOutput::FSRFG || FlipMeterFG_Dx12::OwnGenerator())))
                drawMultiplier(0.0f, "##FgTileMultiplier");
            else
                TileUnavailable();
            IlionTheme::Tiles::page.tinted = false;
            if (canTurn)
            {
                if (IlionTheme::Tiles::Corner("##FgTileKey", keyText, isOn))
                {
                    if (externalFg)
                        TurnGameDlssg(!isOn);
                    else
                        ToggleFrameGeneration(state, config);
                }
                if (ImGui::IsItemHovered())
                    WrappedTooltip("%s", isOn ? Lx("Press to turn Frame Generation off.", "Púlsalo para apagar la Frame Generation.", "Pressione para desligar a Frame Generation.", "Нажмите, чтобы выключить генерацию кадров.")
                                              : Lx("Press to turn Frame Generation on, with the multiplier you had.", "Púlsalo para encender la Frame Generation con el multiplicador que tenías.", "Pressione para ligar a Frame Generation com o multiplicador que você tinha.", "Нажмите, чтобы включить генерацию кадров с прежним множителем."));
            }
            IlionTheme::Tiles::page.corner.clear();
        }
        return;
    }

    // Chosen, loaded, generating and Streamline FG: labels in one column, their values starting at the same place
    const char* names[4] = { Lx("Chosen:", "Elegido:", "Escolhido:", "Выбрано:"), Lx("Loaded:", "Cargado:", "Carregado:", "Загружено:"),
                             Lx("Generating:", "Generando:", "Gerando:", "Генерирует:"), "Streamline FG:" };
    float labelWidth = 0.0f;
    // ILION: SPUTNIK and the Industrial boxes measure only the labels they draw («Streamline FG:» only with its row), so
    // the values sit next to «Elegido / Cargado / Generando» instead of far to the right
    const bool tightStates = fgQuickPart != 0;
    const bool streamlineRow = state.currentFGSwapchain != nullptr && state.activeFgInput == FGInput::DLSSG;
    for (int n = 0; n < 4; n++)
        if (!tightStates || n < 3 || streamlineRow)
            labelWidth = (std::max)(labelWidth, ImGui::CalcTextSize(names[n]).x);

    const auto row = [&](Led led, const char* name, const std::string& value)
    {
        const ImVec2 p = ImGui::GetCursorScreenPos();
        const float h = ImGui::GetTextLineHeight();
        ShellLedAt(ImGui::GetWindowDrawList(), ImVec2(p.x + h * 0.5f, p.y + h * 0.5f), h * 0.22f, led);
        ImGui::Dummy(ImVec2(h, h));
        ImGui::SameLine(0, U(6));
        ImGui::TextColored(Tone(pal::Text2), "%s", name);
        // ILION: the values' column in screen coordinates. SameLine(GetCursorPosX() + n) counted the offset of a table
        // column twice (SameLine adds ColumnsOffset to a position that already holds it): in a column away from the
        // window's left edge the values ran off to the right edge and were cut. They wrap inside their column now
        ImGui::SameLine();
        ImGui::SetCursorScreenPos(ImVec2(p.x + h + U(6) + labelWidth + (tightStates ? U(6) : U(10)), ImGui::GetCursorScreenPos().y));
        if (tightStates)
        {
            // Wrapped a little inside the card's edge, never against it
            ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + (std::max)(ImGui::GetContentRegionAvail().x - U(8), U(40)));
            ImGui::TextWrapped("%s", value.c_str());
            ImGui::PopTextWrapPos();
        }
        else
            ImGui::TextWrapped("%s", value.c_str());
    };

    // ILION 1.5 beta 8: with the game's DLSSG through Nvngx the output is the replacement chosen, not "NoFG"
    const char* chosenNvngx = config->FGInput.value_or_default() == FGInput::NvngxFG && config->FGOutput.value_or_default() == FGOutput::NoFG
                                  ? NvngxFgName(config->FGNvngxReplacement.value_or_default(), true)
                                  : nullptr;
    const std::string chosen = StrFmt("%s / %s", std::string(magic_enum::enum_name(config->FGInput.value_or_default())).c_str(),
                                      chosenNvngx != nullptr ? chosenNvngx
                                                             : config->FGOutput.value_or_default() == FGOutput::Orbita
                                                                 ? Orbita::kTitle
                                                                 : std::string(magic_enum::enum_name(config->FGOutput.value_or_default())).c_str());
    // With the game's DLSSG generating there is no output of ILION ("NoFG"): the generator is named instead
    // Home and Compact: the generator's name only, "external" would push the value to a second line (its pilot and
    // "Generating" already tell it)
    const std::string loaded =
        externalFg && tightStates ? StrFmt("%s / %s", std::string(magic_enum::enum_name(state.activeFgInput)).c_str(), fgStatus.name)
        : externalFg ? StrFmt("%s / %s (%s)", std::string(magic_enum::enum_name(state.activeFgInput)).c_str(), fgStatus.name,
                            Lx("external", "externa", "externa", "внешняя"))
                   : StrFmt("%s / %s", std::string(magic_enum::enum_name(state.activeFgInput)).c_str(),
                            FlipMeterFG_Dx12::OwnGenerator() ? Orbita::kTitle : std::string(magic_enum::enum_name(state.activeFgOutput)).c_str());
    // The game's DLSSG through a replacement: ILION has no output of its own, the input is what must match
    const bool same = externalFg ? config->FGInput.value_or_default() == state.activeFgInput
                                 : config->FGOutput.value_or_default() == state.activeFgOutput && config->FGInput.value_or_default() == state.activeFgInput;

    std::string active = Tr("Off");
    Led activeLed = Led::Off;
    if (running)
    {
        const unsigned multiplier = (unsigned) fg->GetInterpolatedFrameCount() + 1;
        std::string name = fg->Name();
        const std::string suffix = StrFmt(" %ux", multiplier);
        if (name.ends_with(suffix))
            name.erase(name.size() - suffix.size());
        active = StrFmt("%s %s", name.c_str(), OwnTimes(fg).c_str());
        activeLed = Led::Green;
    }
    else if (externalFg)
    {
        // The game's DLSSG: confirmed when its backend reports presented frames, detected when it evaluates with
        // frames to generate, unknown while a replacement is loaded and nothing tells
        if (fgStatus.backendError)
        {
            // ILION v1.4.0: the replacement can't generate (XeMFG XMX: its XeFG context failed)
            active = StrFmt("%s: %s", fgStatus.name, Lx("error, not generating", "error, no genera", "erro, não gera", "ошибка, не генерирует"));
            activeLed = Led::Red;
        }
        else if (fgStatus.notPresented)
        {
            // ILION 1.5.6: an external provider that generates and nothing of it reaches the screen (counted)
            active = StrFmt("%s: %s", fgStatus.name, StrFmt(Lx("%dx asked, not shown", "%dx pedido, no se muestra", "%dx pedido, não aparece",
                                                               "запрошено %dx, не показывается"), fgStatus.requested).c_str());
            activeLed = Led::Red;
        }
        else if (fgStatus.gen == IlionDynamicMfg::Gen::Confirmed || fgStatus.gen == IlionDynamicMfg::Gen::Detected)
        {
            const bool confirmed = fgStatus.gen == IlionDynamicMfg::Gen::Confirmed;
            active = confirmed ? StrFmt("%s %sx (%s)", fgStatus.name, IlionDynamicMfg::Times(fgStatus).c_str(), Lx("measured", "medido", "medido", "измерено"))
                               : StrFmt("%s (%s)", fgStatus.name, Lx("measuring", "midiendo", "medindo", "измеряется"));
            activeLed = confirmed ? Led::Green : Led::Yellow;
        }
        else if (fgStatus.gen == IlionDynamicMfg::Gen::Unknown)
        {
            // Turned off here: known, not a doubt
            active = config->FGDLSSGOverrideInterpolationCount.value_or(-1) == 0
                         ? std::string(Lx("off", "apagada", "desligada", "выкл."))
                         : StrFmt("%s ?", fgStatus.name);
        }
    }

    const char* pendingNote = Lx("The choice is not the one loaded yet: it applies when OptiScaler creates the FG again (in some games, after a restart).",
                                 "La elección aún no es la cargada: se aplica cuando OptiScaler vuelve a crear la FG (en algunos juegos, tras reiniciar).",
                                 "A escolha ainda não é a carregada: aplica-se quando o OptiScaler recria a FG (em alguns jogos, após reiniciar).",
                                 "Выбор ещё не загружен: применится, когда OptiScaler заново создаст FG (в некоторых играх — после перезапуска).");

    // ILION: Home's FPS of the game's DLSSG through a replacement, the figures IlionDynamicMfg already measures (the ones
    // of its state card and the overlay). Without a measurement of both there are no numbers, never an estimate
    std::string fpsNow;
    if (fgQuickPart == 2 && externalFg)
        fpsNow = fgStatus.notPresented
                     ? StrFmt(Lx("%.0f on screen (%.0f generated, not shown)", "%.0f en pantalla (%.0f generados sin mostrar)",
                                 "%.0f na tela (%.0f gerados sem mostrar)", "%.0f на экране (%.0f сгенер., не показаны)"),
                              fgStatus.finalFps, fgStatus.generatedFps)
                 : fgStatus.baseMeasured && fgStatus.finalMeasured && fgStatus.finalFps >= fgStatus.baseFps
                     ? StrFmt(Lx("%.0f base, %.0f on screen", "%.0f base, %.0f en pantalla", "%.0f base, %.0f na tela",
                                 "%.0f база, %.0f на экране"),
                              fgStatus.baseFps, fgStatus.finalFps) // both counted, no figure calculated from another
                     : std::string(Lx("not measured yet", "aún sin medir", "ainda sem medir", "ещё не измерено"));

    const auto drawStates = [&]()
    {
        row(Led::Off, names[0], chosen);
        row(same ? Led::Green : Led::Orange, names[1], loaded);
        if (!same && ImGui::IsItemHovered())
            WrappedTooltip("%s", pendingNote);
        row(activeLed, names[2], active);
        if (!fpsNow.empty())
            row(fgStatus.finalMeasured ? Led::Green : Led::Off, "FPS:", fpsNow);

        // Streamline FG (DLSSG of the game as input): its state, read the same way as its card of the classic menu
        if (state.currentFGSwapchain != nullptr && state.activeFgInput == FGInput::DLSSG)
        {
            if (!ReflexHooks::isReflexHooked())
                row(Led::Red, names[3], Tr("Reflex not hooked"));
            else if ((state.fgLastFrame - state.dlssgLastFrame) < 3)
                row(fg != nullptr && fg->IsActive() ? Led::Green : Led::Orange, names[3], fg != nullptr && fg->IsActive() ? Tr("ON") : Tr("ACTIVATE FG"));
            else if (tightStates)
            {
                row(Led::Off, names[3], Tr("OFF"));
                if (ImGui::IsItemHovered())
                    ImGui::SetTooltip("%s", Lx("Select DLSS Frame Generation in the game", "Elige DLSS Frame Generation en el juego",
                                               "Escolha DLSS Frame Generation no jogo", "Выберите DLSS Frame Generation в игре"));
            }
            else
                row(Led::Off, names[3], std::string(Tr("OFF")) + "  ·  " + Lx("select DLSS Frame Generation in the game", "elige DLSS Frame Generation en el juego",
                                                                             "escolha DLSS Frame Generation no jogo", "выберите DLSS Frame Generation в игре"));
        }
    };

    if (fgQuickPart == 3)
    {
        fgWords = { chosen, loaded, active, {}, same, activeLed };
        if (streamlineRow)
            fgWords.streamline = !ReflexHooks::isReflexHooked()                     ? Tr("Reflex not hooked")
                                 : (state.fgLastFrame - state.dlssgLastFrame) >= 3 ? Tr("OFF")
                                 : fg != nullptr && fg->IsActive()                  ? Tr("ON")
                                                                                    : Tr("ACTIVATE FG");
        return;
    }

    if (fgQuickPart != 0)
    {
        ImGui::GetCurrentWindow()->DC.CurrLineTextBaseOffset = 0.0f; // both columns start level
        ImGui::TextDisabled("%s", fgQuickPart == 1 ? Lx("Multiplier", "Multiplicador", "Multiplicador", "Множитель") : Lx("State", "Estado", "Estado", "Состояние"));
        if (fgQuickPart == 2)
        {
            drawStates();
            return;
        }

        // The multiplier and the switch on one row; without an output loaded its field stays, empty
        const char* switchLabel = Lx("On###QuickFg", "Activada###QuickFg", "Ativada###QuickFg", "Вкл.###QuickFg");
        const float width = (std::max)(U(70), ImGui::GetContentRegionAvail().x - CheckboxWidth(switchLabel) - U(24));
        if (externalFg || (fg != nullptr && (state.activeFgOutput == FGOutput::XeFG || state.activeFgOutput == FGOutput::DLSSG ||
                                             state.activeFgOutput == FGOutput::FSRFG || FlipMeterFG_Dx12::OwnGenerator())))
            drawMultiplier(width, "##SputnikMult");
        else
        {
            ImGui::SetNextItemWidth(width);
            TileUnavailable();
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
                ImGui::SetTooltip("%s", multiplierNote);
        }
        ImGui::SameLine(0.0f, U(16));
        drawSwitch(switchLabel);
        return;
    }

    // Frame Gen > Generation: as approved (switch and multiplier on one row, the states under them)
    drawSwitch(Lx("Frame generation on###QuickFg", "Generación activada###QuickFg", "Geração ativada###QuickFg", "Генерация включена###QuickFg"));
    ImGui::SameLine(0, U(24));
    drawMultiplier(U(130), "Frame Gen##QuickMult");

    // Chosen, loaded and active, apart, a little below the switch row
    ImGui::Dummy(Sz(0.f, 5.f));
    drawStates();
    if (!same)
        TextWrappedColored(Tone(pal::Orange), "%s", pendingNote);

    // ILION v1.4.0 R2: Radeon Anti-Lag switched on in Adrenalin was seen to break frame pacing with frame generation.
    // Only a notice: ILION doesn't read or change the driver's setting
    if (IdentifyGpu::getPrimaryGpu().vendorId == VendorId::AMD)
    {
        ImGui::Dummy(Sz(0.f, 4.f));
        TextWrappedColored(Tone(pal::Dim), "%s",
                           Lx("AMD Anti-Lag switched on in Adrenalin can cause stutter and frame pacing problems with Frame Generation. "
                              "Switching it off is recommended.",
                              "AMD Anti-Lag activado desde Adrenalin puede provocar tirones y problemas de frame pacing con Frame "
                              "Generation. Se recomienda desactivarlo.",
                              "O AMD Anti-Lag ativado no Adrenalin pode causar travamentos e problemas de frame pacing com a Frame "
                              "Generation. Recomenda-se desativá-lo.",
                              "AMD Anti-Lag, включённый в Adrenalin, может вызывать рывки и проблемы с равномерностью кадров при "
                              "генерации кадров. Рекомендуется отключить его."));
    }
}

void MenuCommon::RenderIlionShell(RenderMenuContext& ctx)
{
    using namespace IlionShell;
    auto& state = ctx.state;
    auto config = ctx.config;
    auto& io = ctx.io;
    IFeature* feature = ctx.currentFeature;

    IlionChanges::Look(_limitFps, _mipBias, currentBackend);
    ExternalFg(); // the search for MFG SUPER MOTION starts with the menu, as in the classic layout
    AdvanceReShadePanel();

    // ILION designs: green (1), blue (2) or white and orange (3, its own shape: ilion_white.inl)
    const int design = UiDesignShown(config) ? uiDesign : 0;
    IlionTheme::shellDesign = design;
    W = design != 0 ? 1760.0f : 1600.0f;
    H = design == 3 ? 1064.0f : design != 0 ? 1012.0f : 1000.0f;
    S = ScaleFor(io, config);
    IlionTheme::shellRound = U(design == 3 ? 3.f : design != 0 ? 11.f : 8.f);
    IlionTheme::shellCardRound = U(design == 3 ? 5.f : design != 0 ? 16.f : 10.f);
    const bool olive = UiThemeIndex(config) == 1;
    const bool compact = UiCompact(config); // ILION dev.73: the Compact presentation (Full is the default)
    const bool sputnik = UiSputnik(config); // ILION v1.4.1.1: the SPUTNIK presentation
    // The Industrial look, tidied (Clean Olive and Compact too): equal framed boxes, and the complete cards behind the bars of each page
    const bool framed = design == 0 && !sputnik;
    IlionTheme::Tiles::page.framed = framed;
    if (framed)
        IlionTheme::shellRound = IlionTheme::shellCardRound = U(4.f);
    IlionTheme::shellGround = design != 0 || framed ? config->MenuGround.value_or_default() : 0.0f; // only where its slider is
    const bool oliveFull = framed && olive && !compact;
    IlionTheme::letter = oliveFull ? 1.12f : 1.0f;
    IlionTheme::SetShellTheme(design != 0 ? design + 1 : oliveFull ? 5 : olive ? 1 : 0); // ILION dev.70: Industrial or Clean Olive

    // The controls of the menu take the look of the new interface while it draws, in its single mode
    struct ShellScope
    {
        ShellScope()
        {
            IlionTheme::shell = true;
            shellActive = true;
            if (IlionTheme::shellLight)
            {
                // The older texts take their colours from the theme below, made for a dark ground
                IlionTheme::Text = IlionTheme::TextTitle = pal::Text;
                IlionTheme::TextDim = pal::Text2;
                IlionTheme::LampGreen = ImVec4(0.118f, 0.478f, 0.118f, 1.0f);
                IlionTheme::LampAmber = pal::Yellow;
                IlionTheme::LampRed = pal::Red;
            }
        }
        const ImVec4 kept[6] = { IlionTheme::Text, IlionTheme::TextTitle, IlionTheme::TextDim, IlionTheme::LampGreen, IlionTheme::LampAmber, IlionTheme::LampRed };
        ~ShellScope()
        {
            IlionTheme::Text = kept[0];
            IlionTheme::TextTitle = kept[1];
            IlionTheme::TextDim = kept[2];
            IlionTheme::LampGreen = kept[3];
            IlionTheme::LampAmber = kept[4];
            IlionTheme::LampRed = kept[5];
            IlionTheme::shell = false;
            IlionTheme::letter = 1.0f;
            shellActive = false;
            shellSimple = false;
            shellCompact = false;
        }
    } shellScope;
    shellSimple = olive || compact; // ILION dev.71: Clean Olive's simpler pages; dev.73: also the Compact presentation
    shellCompact = compact;
    fUi = IlionTheme::modernFont != nullptr ? IlionTheme::modernFont : ImGui::GetFont();
    fBrand = IlionTheme::crtTitleFont != nullptr ? IlionTheme::crtTitleFont : fUi;
    if (design != 0)
        fBrand = fUi; // both designs share letter, sizes and places: only their colours differ
    const int li = LangIndex();

    size_t tabCount = 0;
    const MenuTab* tabs = MenuTabs(tabCount);
    const bool essential = false; // a single mode for now

    const auto tabIndex = [&](const char* label)
    {
        for (int i = 0; i < (int) tabCount; i++)
        {
            if (strcmp(tabs[i].label, label) == 0)
                return i;
        }
        return -1;
    };

    // The same rules as the classic sidebar: Essential hides some tabs, Custom follows its setting
    const auto tabVisible = [&](int i)
    {
        if (i < 0)
            return false;
        if (essential && EssentialHidesTab(tabs[i].label))
            return false;
        if (strcmp(tabs[i].label, "Custom") == 0)
            return config->CustomTabEnabled.value_or_default();
        return tabs[i].visible == nullptr || tabs[i].visible(ctx);
    };

    // Sub-sections of the modules: a tab of the menu and the layout the new interface gives it --------------------
    // clang-format off
    // The cards of the Expert pages of the new designs (the other styles draw these two pages in their own boxes): the
    // figures are only in the information panel, the FG screens and the detailed latency meters in "Meters"
    static const ShellLayout lFrameGen { { "fg_selection", "@fg_quick" },
                                          { "@fg_state", "fg_xefg", "fg_fsrfg", "fg_orbita", "fg_dlssg", "fg_nvngx", "fg_optifg", "fg_reprojection", "fg_fsrfg_inputs" } };
    static const ShellLayout lLatency { { "framerate", "vsync", "low_latency" }, { "ilion_latency", "ilion_regulator", "@latency_monitor" }, false, true };
    static const ShellLayout lImage { { "gfx_color", "gfx_advanced" }, { "sharpness", "mipmap", "anisotropy" } };
    static const ShellLayout lReShade { { "reshade", "@reshade_manage" }, {} };
    static const ShellLayout lCompare { { "@compare_info", "gfx_compare" }, { "magnifier" } };
    static const ShellLayout lOverlay { { "fps_overlay" }, {} };
    static const ShellLayout lBenchmark { { "benchmark" }, {} };
    static const ShellLayout lMenu { { "theme" }, { "menu_scale", "keybinds" } };
    static const ShellLayout lStatus { { "status_summary", "@fg_status", "@nr_status", "status_system", "status_init" },
                                       { "@upscaler_diag", "@latency_report", "status_detected", "status_hooks" } };
    static const ShellLayout lCompat { { "init_flags", "fsr_common", "upscaler_inputs", "shaders_limits" },
                                       { "spoofing", "plugins", "barriers", "root_signatures" }, true };
    static const ShellLayout lLog { { "logging" }, {}, true };
    static const ShellLayout lMeters { { "@fg_instruments" }, { "@latency_meters" } };
    static const ShellLayout lReadings { { "fps_overlay" }, {} }; // what the overlay shows, a page of its own in the new designs
    static const ShellLayout dSummary { { "status_summary" }, {} };
    static const ShellLayout dUpscaler { { "@upscaler_diag" }, {} };
    static const ShellLayout dFrameGen { { "@fg_status", "@fg_instruments" }, {} };
    static const ShellLayout dNr { { "@nr_status" }, {} };
    static const ShellLayout dLatency { { "@latency_meters", "@latency_report" }, {} };
    static const ShellLayout dSystem { { "status_system" }, {} };
    static const ShellLayout dDetected { { "status_detected", "status_hooks", "status_init" }, {} };

    struct Sub
    {
        int section;
        const char* name[4];
        const char* tab;
        const ShellLayout* layout;
        int flow; // 0: the layout; -1: the cards split at half height; n: the right column starts at the card n
    };

    static const Sub subs[] = {
        { 2, { "Generation", "Generación", "Geração", "Генерация" }, "Frame Gen", &lFrameGen, 0 },
        { 2, { "External FG", "FG externo", "FG externo", "Внешний FG" }, "External FG", nullptr, 0 },
        { 2, { "Anti-Ghosting", "Anti-Ghosting", "Anti-Ghosting", "Anti-Ghosting" }, "Anti-Ghosting", nullptr, -1 },
        { 3, { "Latency & FPS", "Latencia y FPS", "Latência e FPS", "Задержка и FPS" }, "Latency & FPS", &lLatency, 0 },
        { 4, { "Image", "Imagen", "Imagem", "Изображение" }, "Graphics", &lImage, 0 },
        { 4, { "Neural Rendering", "Neural Rendering", "Neural Rendering", "Neural Rendering" }, "Neural Rendering", nullptr, 2 },
        // ILION 1.5.0: OpenRR, only in Industrial Full (its tab is hidden elsewhere). One card a column, no scrollbar:
        // left the settings and the state, right the guides and the advanced execution
        { 4, { "Ray Reconstruction", "Ray Reconstruction", "Ray Reconstruction", "Ray Reconstruction" }, "Ray Reconstruction", nullptr, 1 },
        { 4, { "ReShade", "ReShade", "ReShade", "ReShade" }, "Graphics", &lReShade, 0 },
        { 4, { "Comparison", "Comparación", "Comparação", "Сравнение" }, "Graphics", &lCompare, 0 },
        { 5, { "Overlay", "Overlay", "Overlay", "Оверлей" }, "Overlay", &lOverlay, 0 },
        { 5, { "Benchmark", "Benchmark", "Benchmark", "Бенчмарк" }, "Benchmark", &lBenchmark, 0 },
        { 6, { "Appearance and menu", "Apariencia y menú", "Aparência e menu", "Внешний вид и меню" }, "Menu", &lMenu, 0 },
        { 6, { "Pinned cards", "Tarjetas ancladas", "Cartões fixados", "Закреплённые карточки" }, "Custom", nullptr, 0 },
        { 7, { "Status", "Estado", "Estado", "Состояние" }, "Help / Status", &lStatus, 0 },
        { 7, { "Compatibility", "Compatibilidad", "Compatibilidade", "Совместимость" }, "Compatibility", &lCompat, 0 },
        { 7, { "Log", "Registro", "Registro", "Журнал" }, "Help / Status", &lLog, 0 },
        { 8, { "Profiles", "Perfiles", "Perfis", "Профили" }, "Profiles", nullptr, 0 },
        { 9, { "Community", "Comunidad", "Comunidade", "Сообщество" }, "Community", nullptr, 0 },
        { 7, { "Meters", "Medidores", "Medidores", "Измерители" }, "Help / Status", &lMeters, 0 }, // new designs only
        { 5, { "Readings", "Lecturas", "Leituras", "Показания" }, "Overlay", &lReadings, 0 },       // new designs only
    };
    // clang-format on
    constexpr int subCount = (int) std::size(subs);
    constexpr int subReShade = 7, subCompare = 8; // ILION 1.5.0: Ray Reconstruction is sub 6

    // A tab asked for by another part of the menu: the first sub-section that shows it
    const bool tabAsked = requestedMenuTab != nullptr;
    if (requestedMenuTab != nullptr)
    {
        if (strcmp(requestedMenuTab, "Upscaling") == 0)
            section = 1;

        for (int k = 0; k < subCount; k++)
        {
            if (strcmp(subs[k].tab, requestedMenuTab) == 0)
            {
                section = subs[k].section;
                subTab[section] = k;
                break;
            }
        }

        requestedMenuTab = nullptr;
    }

    // ILION dev.71: Clean Olive has no Status & compatibility module (Industrial and Traditional keep it)
    constexpr int kStatusSection = 7;
    const bool gpuTuningShown = UiThemeIndex(config) == 0 && !compact && !sputnik;
    const auto sectionShown = [&](int i)
    {
        return !(olive && i == kStatusSection) && !(compact && i == kCommunitySection) &&
               (i != kGpuTuningSection || gpuTuningShown);
    };
    // PERFILES → COMPARTIR → COMUNIDAD y COMUNIDAD → DESCARGAR → PERFILES
    if (IlionCommunityUi::requestedSection >= 0)
    {
        section = IlionCommunityUi::requestedSection == 9 ? kCommunitySection : kProfilesSection;
        IlionCommunityUi::requestedSection = -1;
    }
    if (!sectionShown(section))
        section = 0;

    // Window -------------------------------------------------------------------------------------------------------
    // ILION dev.73: the Compact presentation has its own size; the window is centred again when the presentation changes
    static int lastCompact = -1;
    const int presentation = sputnik ? 2 : compact ? 1 : 0;
    const bool presentationChanged = lastCompact != -1 && lastCompact != presentation;
    lastCompact = presentation;
    const ImVec2 size = sputnik ? Sz(kSputnikW, sputnikH) : compact ? Sz(kCompactW, kCompactH) : Sz(W, H);
    ImGui::SetNextWindowSize(size, ImGuiCond_Always);
    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f), presentationChanged ? ImGuiCond_Always : ImGuiCond_Appearing,
                            ImVec2(0.5f, 0.5f));
    // Moved by the user: kept on the screen before it is drawn, so its ground and its content stop together at the edge
    if (const ImGuiWindow* moved = ImGui::FindWindowByName("ILION###IlionShell"); moved != nullptr && moved->WasActive && !presentationChanged)
    {
        const ImVec2 fixed(std::clamp(moved->Pos.x, 0.0f, (std::max)(0.0f, io.DisplaySize.x - size.x)),
                           std::clamp(moved->Pos.y, 0.0f, (std::max)(0.0f, io.DisplaySize.y - size.y)));
        if (fixed.x != moved->Pos.x || fixed.y != moved->Pos.y)
            ImGui::SetNextWindowPos(fixed, ImGuiCond_Always);
    }
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, design != 0 ? 0.0f : 1.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, U(design == 3 ? 7.0f : design != 0 ? 22.0f : 6.0f));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, Tone(pal::Bg));
    ImGui::PushStyleColor(ImGuiCol_Border, Tone(pal::Line));

    const bool open = ImGui::Begin("ILION###IlionShell", nullptr,
                                   ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse |
                                       ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse |
                                       ImGuiWindowFlags_NoSavedSettings);
    ImGui::PopStyleVar(3);

    if (!open)
    {
        ImGui::End();
        ImGui::PopStyleColor(2);
        return;
    }

    // Moved by the user: kept on the screen
    {
        const ImVec2 pos = ImGui::GetWindowPos();
        const ImVec2 fixed(std::clamp(pos.x, 0.0f, (std::max)(0.0f, io.DisplaySize.x - size.x)),
                           std::clamp(pos.y, 0.0f, (std::max)(0.0f, io.DisplaySize.y - size.y)));
        if (fixed.x != pos.x || fixed.y != pos.y)
            ImGui::SetWindowPos(fixed);
    }

    O = ImGui::GetWindowPos();
    ImDrawList* dl = ImGui::GetWindowDrawList();

    // States read once for the sidebar, the cards and the top strip ------------------------------------------------
    const bool upscalerOn = feature != nullptr && feature->IsInited() && !feature->IsFrozen();
    const bool upscalerIdle = feature != nullptr && feature->IsInited() && feature->IsFrozen();

    std::string fgText = Tr("Off");
    Led fgLed = Led::Off;
    {
        auto fg = state.CurrentFG();
        if (fg != nullptr && fg->IsActive() && !fg->IsPaused())
        {
            const unsigned multiplier = (unsigned) fg->GetInterpolatedFrameCount() + 1;
            std::string fgName = fg->Name();
            const std::string suffix = StrFmt(" %ux", multiplier);
            if (fgName.ends_with(suffix))
                fgName.erase(fgName.size() - suffix.size());
            fgText = StrFmt("%s %s", fgName.c_str(), OwnTimes(fg).c_str());
            fgLed = Led::Green;
        }
        else
        {
            const auto external = GetExternalFgStatus(state.DlssgDetectedInterpolationCount(), state.activeFgNvngx,
                                                      state.swapchainApi == DX12 || state.swapchainApi == Vulkan);
            if (external.kind == ExternalFgStatus::Kind::Active)
            {
                fgText = external.text;
                fgLed = Led::Green;
            }
            else if (external.kind == ExternalFgStatus::Kind::Unknown)
            {
                fgText = external.text;
                fgLed = Led::Yellow;
            }
        }
    }

    const bool latencyOn = InputCommon::low_latency_on() && InputCommon::active_output() != LowLatencyMode::None;
    const float fpsLimit = config->FramerateLimit.value_or_default();

    const bool nrEnabled = config->DlssNrEnabled.value_or_default();
    const bool nrRunning = DlssNr::Mochi::RecentlyActive();
    // ILION 1.5.0: OpenRR running lights Mejoras too (Industrial Full only)
    const bool rrRunning = OpenRrUiAllowed(config) && IlionOpenRr::Loaded() && IlionOpenRr::RrRunning(IlionOpenRr::Get().telemetry);

    const Led sectionLed[kSectionCount] = {
        Led::Off,
        upscalerOn ? Led::Green : upscalerIdle ? Led::Yellow : Led::Off,
        fgLed,
        latencyOn || fpsLimit > 0.0f ? Led::Green : Led::Off,
        nrRunning || rrRunning ? Led::Green : nrEnabled ? Led::Yellow : Led::Off,
        config->ShowFps.value_or_default() ? Led::Green : Led::Off,
        Led::Off,
        Led::Off,
        Led::Off,
        Led::Off, // community
        Led::Off, // GPU tuning
    };

    // ILION dev.72: ILION Advisor's parts as functions of the shell, so another presentation can show them. Each one is
    // called where its code was, in the same order: the facts are gathered once a second as before, nothing twice
    // The facts and the held suggestion (advFacts, advShown)
    const auto advisorUpdate = [&]()
    {
        if (ImGui::GetTime() - advLastRun >= 1.0)
        {
            advLastRun = ImGui::GetTime();
            IlionAdvisor::Facts f;
            const auto& gpu = IdentifyGpu::getPrimaryGpu();
            f.vendor = gpu.vendorId == VendorId::AMD ? IlionAdvisor::Vendor::Amd : gpu.vendorId == VendorId::Nvidia ? IlionAdvisor::Vendor::Nvidia
                       : gpu.vendorId == VendorId::Intel ? IlionAdvisor::Vendor::Intel : IlionAdvisor::Vendor::Unknown;
            f.vramGb = gpu.dedicatedVramInBytes / 1073741824.0;
            if (f.vendor == IlionAdvisor::Vendor::Amd)
                f.arch = gpu.amdHwGeneration == device_info::HwGeneration::kGfx12  ? IlionAdvisor::Arch::Rdna4
                         : gpu.amdHwGeneration == device_info::HwGeneration::kGfx11 ? IlionAdvisor::Arch::Rdna3
                         : gpu.amdHwGeneration == device_info::HwGeneration::kGfx10_3 ? IlionAdvisor::Arch::Rdna2
                                                                                     : IlionAdvisor::Arch::AmdOther;
            else if (f.vendor == IlionAdvisor::Vendor::Nvidia)
                f.arch = gpu.dlssCapable ? IlionAdvisor::Arch::NvidiaDlss : IlionAdvisor::Arch::NvidiaOther;
            else if (f.vendor == IlionAdvisor::Vendor::Intel)
                f.arch = f.vramGb >= 2.0 ? IlionAdvisor::Arch::IntelArc : IlionAdvisor::Arch::IntelOther;

            f.upscalerRunning = upscalerOn;
            f.outWidth = upscalerOn ? (int) feature->TargetWidth() : (int) io.DisplaySize.x;
            f.outHeight = upscalerOn ? (int) feature->TargetHeight() : (int) io.DisplaySize.y;
            f.renderRatio = upscalerOn && feature->RenderWidth() > 0 ? (double) feature->TargetWidth() / feature->RenderWidth() : 1.0;
            f.refreshHz = RefreshHz(_handle);

            // The last presented frames: their median and how steady they are
            {
                std::vector<double> recent;
                const auto& times = state.frameTimes;
                for (size_t k = times.size() > 180 ? times.size() - 180 : 0; k < times.size(); k++)
                    if (times[k] > 0.0)
                        recent.push_back(times[k]);
                if (recent.size() >= 90)
                {
                    double mean = 0.0;
                    for (double v : recent)
                        mean += v;
                    mean /= recent.size();
                    double var = 0.0;
                    for (double v : recent)
                        var += (v - mean) * (v - mean);
                    f.frametimeCv = mean > 0.0 ? std::sqrt(var / recent.size()) / mean : 1.0;
                    std::nth_element(recent.begin(), recent.begin() + recent.size() / 2, recent.end());
                    const double median = recent[recent.size() / 2];
                    f.presentedFps = median > 0.0 ? 1000.0 / median : 0.0;
                    f.samplesStable = f.presentedFps > 0.0 && f.frametimeCv < 0.5;
                }
            }

            // Frame generation: what generates now, the real frames MFG cost counts, the copy of the FG options
            auto fg = state.CurrentFG();
            const bool ownFg = fg != nullptr && fg->IsActive() && !fg->IsPaused();
            const bool dynamicMfg = state.dlssgLastSetMode == sl::DLSSGMode::eDynamic;
            if (ownFg)
            {
                f.fgGenerating = true;
                f.fgEffectiveMultiplier = (int) fg->GetInterpolatedFrameCount() + 1;
                f.fgMultiplierReliable = !dynamicMfg && (state.activeFgOutput == FGOutput::XeFG || state.activeFgOutput == FGOutput::FSRFG ||
                                                         state.activeFgOutput == FGOutput::DLSSG);
            }
            else if (state.DlssgDetectedInterpolationCount() > 0)
            {
                f.fgGenerating = true;
                f.fgEffectiveMultiplier = state.DlssgDetectedInterpolationCount() + 1;
                f.fgMultiplierReliable = !dynamicMfg;
                // ILION 1.5.6: the one counted at the presents, or not known
                {
                    const auto external = IlionDynamicMfg::Get();
                    f.fgMultiplierReliable = f.fgMultiplierReliable && external.appliedSource == IlionDynamicMfg::AppliedSource::Measured;
                    if (f.fgMultiplierReliable)
                        f.fgEffectiveMultiplier = external.multiplier;
                }
            }
            if (mfgCost.generating && !mfgCost.unmeasurable && mfgCost.current > 0.0)
                f.realBaseFps = mfgCost.current;
            for (double r : mfgCost.reference)
                f.referenceBaseFps = (std::max)(f.referenceBaseFps, r > 0.0 ? r : 0.0);
            if (mfgCost.reference[MfgCostState::Presents] > 0.0)
                f.referenceBaseFps = mfgCost.reference[MfgCostState::Presents];

            f.fgLoaded = state.activeFgOutput == FGOutput::XeFG ? IlionAdvisor::XeFG : state.activeFgOutput == FGOutput::FSRFG ? IlionAdvisor::FsrFG
                         : state.activeFgOutput == FGOutput::DLSSG ? IlionAdvisor::Dlssg : IlionAdvisor::NoFg;
            f.fgEvaluated = fgOptionsSnapshot.evaluated;
            f.fgUsable[IlionAdvisor::XeFG] = fgOptionsSnapshot.outputUsable[(int) FGOutput::XeFG];
            f.fgUsable[IlionAdvisor::FsrFG] = fgOptionsSnapshot.outputUsable[(int) FGOutput::FSRFG];
            f.fgUsable[IlionAdvisor::Dlssg] = fgOptionsSnapshot.outputUsable[(int) FGOutput::DLSSG];
            f.fgMaxMultiplier[IlionAdvisor::FsrFG] = 2; // FSR FG makes one frame (its own combo offers no more)
            if (fg != nullptr && f.fgLoaded != IlionAdvisor::NoFg && f.fgLoaded != IlionAdvisor::FsrFG)
                f.fgMaxMultiplier[f.fgLoaded] = fg->GetMaxInterpolationCount() + 1;

            // Upscalers usable here, as the catalogue decides it
            const auto catalog = GatherUpscalers(feature);
            for (const auto& v : catalog.variants)
                if (v.usable && v.family >= 0 && v.family < IlionAdvisor::FamilyCount)
                    f.familyUsable[v.family] = true;

            // Neural Rendering
            const auto nr = NrSwitchStateNow();
            f.nrGpuOk = DlssNr::Mochi::InstalledSeen() && DlssNr::Mochi::SupportedGpu().ok; // Mochizuki installed, AMD RDNA 3/4
            f.nrReady = nr.ready;
            f.nrRestart = nr.restart;
            f.fgXeFgChosen = config->FGOutput.value_or_default() == FGOutput::XeFG || state.activeFgOutput == FGOutput::XeFG;

            advFacts = f;
            const auto advice = IlionAdvisor::Evaluate(f);
            const int signature = IlionAdvisor::Signature(advice);
            if (!advHasShown || signature == IlionAdvisor::Signature(advShown))
            {
                advShown = advice;
                advHasShown = true;
                advPending = -1;
            }
            else if (signature != advPending)
            {
                advPending = signature;
                advPendingSince = ImGui::GetTime();
            }
            else if (ImGui::GetTime() - advPendingSince >= IlionAdvisor::kHoldSeconds)
            {
                advShown = advice;
                advPending = -1;
            }
        }
    };

    // The diagnosis popup (opened with OpenPopup("##IlionAdvisorPopup") from the same ID stack). It changes nothing
    const auto advisorDiagnosis = [&]()
    {
        ImGui::SetNextWindowSize(Sz(700, 0), ImGuiCond_Always);
        PushContentStyle();
        ImGui::PushStyleColor(ImGuiCol_PopupBg, Tone(ImVec4(0.045f, 0.052f, 0.048f, 0.99f)));
        ImGui::PushFont(fUi, U(16.f));
        if (ImGui::BeginPopup("##IlionAdvisorPopup"))
        {
            const auto& adv = advShown;
            const auto& f = advFacts;
            ImGui::PushFont(fBrand, U(22.f));
            ImGui::TextColored(Tone(pal::Green), "ILION ADVISOR");
            ImGui::PopFont();
            ImGui::TextColored(Tone(pal::Text2), "%s", Lx("A starting suggestion from what ILION knows here. ILION changes no setting.",
                                                         "Sugerencia inicial a partir de lo que ILION sabe aquí. ILION no cambia ningún ajuste.",
                                                         "Sugestão inicial a partir do que o ILION sabe aqui. O ILION não muda nenhum ajuste.",
                                                         "Начальная рекомендация по данным ILION. ILION ничего не меняет."));
            IlionTheme::SectionPlate(Lx("Hardware and screen", "Hardware y pantalla", "Hardware e tela", "Оборудование и экран"));
            const auto& gpu = IdentifyGpu::getPrimaryGpu();
            ImGui::Text("GPU: %s  ·  %.0f GB", gpu.name.c_str(), f.vramGb);
            ImGui::Text("%s: %dx%d  ·  %s", Lx("Output", "Salida", "Saída", "Выход"), f.outWidth, f.outHeight,
                        f.refreshHz > 0.0 ? StrFmt("%.0f Hz", f.refreshHz).c_str() : Lx("refresh unknown", "frecuencia desconocida", "frequência desconhecida", "частота неизвестна"));
            const char* baseFrom = adv.base == IlionAdvisor::Base::Measured       ? Lx("measured now", "medidos ahora", "medidos agora", "измерено сейчас")
                                   : adv.base == IlionAdvisor::Base::MeasuredBefore ? Lx("measured before (MFG cost reference)", "medidos antes (referencia de Coste MFG)", "medidos antes (referência do Custo MFG)", "измерено ранее (эталон MFG)")
                                   : adv.base == IlionAdvisor::Base::Estimated      ? Lx("estimated: presented / multiplier", "estimados: presentados / multiplicador", "estimados: apresentados / multiplicador", "оценка: показано / множитель")
                                                                                    : Lx("unknown", "desconocidos", "desconhecidos", "неизвестно");
            if (adv.base != IlionAdvisor::Base::None)
                ImGui::Text("%s: %.0f FPS (%s)", Lx("Base FPS", "FPS base", "FPS base", "Базовые FPS"), adv.baseFps, baseFrom);
            else
                ImGui::Text("%s: %s", Lx("Base FPS", "FPS base", "FPS base", "Базовые FPS"), baseFrom);
            ImGui::Text("%s: %.0f FPS", Lx("Target used", "Objetivo usado", "Alvo usado", "Цель"), adv.targetFps);

            IlionTheme::SectionPlate(Lx("Suggested setting", "Configuración sugerida", "Configuração sugerida", "Рекомендуемая настройка"));
            if (ImGui::BeginTable("##AdvRows", 3, ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_NoSavedSettings))
            {
                const auto row = [&](const char* name, const std::string& value, IlionAdvisor::Level level, bool prudent)
                {
                    ImGui::TableNextColumn();
                    ImGui::TextColored(Tone(pal::Text2), "%s", name);
                    ImGui::TableNextColumn();
                    ImGui::TextUnformatted(value.c_str());
                    ImGui::TableNextColumn();
                    ImGui::TextColored(Tone(LevelColour(level)), "%s%s", LevelText(level),
                                       prudent ? Lx(" · prudent start", " · inicio prudente", " · início prudente", " · осторожный старт") : "");
                };
                row(Lx("Upscaling", "Escalado", "Escala", "Масштаб"), adv.scaling ? Lx("on", "activado", "ligado", "вкл.") : Lx("off (native)", "desactivado (nativo)", "desligado (nativo)", "выкл. (натив)"),
                    adv.scalingLevel, adv.scalingPrudent);
                row(Lx("Technology / mode", "Tecnología / modo", "Tecnologia / modo", "Технология / режим"),
                    (adv.family >= 0 ? std::string(familyNames[adv.family]) : std::string("-")) + "  ·  " + QualityText(adv.quality), adv.techLevel, false);
                row("Frame Generation", adv.fg ? StrFmt("%s (%s)", Lx("on", "activada", "ligada", "вкл."), FgOutName(adv.fgOut))
                                               : std::string(Lx("off", "desactivada", "desligada", "выкл.")), adv.fgLevel, adv.fgPrudent);
                row(Lx("Multiplier", "Multiplicador", "Multiplicador", "Множитель"), adv.fg ? StrFmt("x%d", adv.multiplier) : std::string("-"), adv.fgLevel, false);
                row("Neural Rendering", adv.nr ? Lx("on", "activado", "ligado", "вкл.") : Lx("off", "desactivado", "desligado", "выкл."), adv.nrLevel, false);
                row(Lx("Latency", "Latencia", "Latência", "Задержка"), Lx("Intelligent activation: Automatic", "Activación inteligente: Automática", "Ativação inteligente: Automática", "Умная активация: авто"),
                    IlionAdvisor::Level::Verified, false);
                ImGui::EndTable();
            }

            const auto notes = [&](bool warnings)
            {
                for (const auto* list : { &adv.scalingNotes, &adv.techNotes, &adv.fgNotes, &adv.nrNotes, &adv.latencyNotes })
                    for (const Note n : *list)
                        if (NoteIsWarning(n) == warnings)
                        {
                            ImGui::Bullet();
                            if (warnings)
                                ImGui::TextColored(Tone(pal::Yellow), "%s", NoteText(n));
                            else
                                ImGui::TextWrapped("%s", NoteText(n));
                        }
            };
            IlionTheme::SectionPlate(Lx("Why", "Motivos", "Motivos", "Причины"));
            ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + U(660));
            notes(false);
            IlionTheme::SectionPlate(Lx("Warnings and limits", "Advertencias y límites", "Avisos e limites", "Предупреждения"));
            notes(true);
            ImGui::TextColored(Tone(pal::Dim), "%s", Lx("Compatibility comes from ILION's own checks; a technology that runs is not proof that it is the best choice. No FPS are predicted.",
                                                       "La compatibilidad sale de las comprobaciones de ILION; que una tecnología funcione no demuestra que sea la mejor opción. No se predicen FPS.",
                                                       "A compatibilidade vem das verificações do ILION; uma tecnologia funcionar não prova que seja a melhor. Não se preveem FPS.",
                                                       "Совместимость — из проверок ILION; работающая технология не обязательно лучшая. FPS не прогнозируются."));
            ImGui::PopTextWrapPos();
            ImGui::EndPopup();
        }
        ImGui::PopFont();
        ImGui::PopStyleColor();
        PopContentStyle();
    };

    // ILION v1.4.1.1 SPUTNIK: one screen with the main controls of the same engine (the upscaler catalogue, the FG
    // selectors and quick controls, the latency reducer), no tabs. Nothing here changes a setting by
    // itself; Apply saves through SaveIni, Reset asks first and resets only these settings
    if (sputnik)
    {
        constexpr float SW = kSputnikW;
        const float SH = sputnikH;
        const ImVec4 rust(0.55f, 0.16f, 0.12f, 1.f), rustLit(0.66f, 0.21f, 0.15f, 1.f), sand(0.92f, 0.87f, 0.74f, 1.f),
            sandPlate(0.66f, 0.64f, 0.50f, 1.f), olive(0.24f, 0.26f, 0.18f, 1.f), graphite(0.07f, 0.075f, 0.07f, 1.f),
            frame(0.30f, 0.31f, 0.26f, 1.f), dark(0.09f, 0.09f, 0.08f, 1.f);

        dl->AddRectFilled(P(0, 0), P(SW, SH), Col(graphite), U(6.0f));
        // Title bar: rust, OPTISCALERION, back to the previous presentation and close
        dl->AddRectFilled(P(0, 0), P(SW, 58), Col(rust), U(6.0f), ImDrawFlags_RoundCornersTop);
        Text(fBrand, 34.f, ImVec2(22, 9), sand, "ILION - SPUTNIK");
        const auto barKey = [&](const char* id, const char* glyph, float x, const char* tip) -> bool
        {
            At(x, 9);
            const bool pressed = ImGui::InvisibleButton(id, Sz(40, 40));
            if (ImGui::IsItemHovered())
            {
                dl->AddRectFilled(P(x, 9), P(x + 40, 49), Col(rustLit), U(2.f));
                ImGui::SetTooltip("%s", tip);
            }
            Text(fBrand, 30.f, ImVec2(x + 20 - Measure(fBrand, 30.f, glyph).x * 0.5f, 10), sand, glyph);
            return pressed;
        };
        if (barKey("##SputnikClose", "X", SW - 56, Tr("Close")))
            CloseMainMenu(io);
        TochkaLink(22 + Measure(fBrand, 34.f, "ILION - SPUTNIK").x + 20, SW - 212, 29, 36, 19.f, sand, ImVec4(1.f, 1.f, 1.f, 1.f)); // ILION 1.5.5

        // Performance bar: only what ILION measures; "--" when there is no measurement
        {
            const ImVec2 a(16, 72), b(SW - 16, 152);
            dl->AddRectFilled(P(a), P(b), Col(olive));
            const auto fgNow = IlionDynamicMfg::Get();
            const auto& gpuHeader = HeaderGpu();
            const bool upscaling = feature != nullptr && feature->IsInited() && !feature->IsFrozen() && feature->RenderWidth() > 0;
            const unsigned outW = upscaling ? feature->TargetWidth() : state.currentSwapchainDesc.BufferDesc.Width;
            const unsigned outH = upscaling ? feature->TargetHeight() : state.currentSwapchainDesc.BufferDesc.Height;
            const bool generating = fgNow.multiplier > 1 && (fgNow.gen == IlionDynamicMfg::Gen::Confirmed || fgNow.gen == IlionDynamicMfg::Gen::Detected) &&
                                    !fgNow.backendError;
            // Presents measured by ILION; its own FG, what was counted going out (IlionDynamicMfg)
            const double finalFps = generating && fgNow.own ? (fgNow.finalMeasured ? (double) fgNow.finalFps : 0.0)
                                    : ctx.frameTime > 0.0   ? 1000.0 / ctx.frameTime
                                                            : 0.0;
            const std::string cells[6][2] = {
                { Lx("Resolution", "Resolución", "Resolução", "Разрешение"), outW > 0 ? StrFmt("%ux%u", outW, outH) : std::string("--") },
                { Lx("Internal", "Interna", "Interna", "Внутреннее"),
                  upscaling ? StrFmt("%ux%u (%.0f%%)", feature->RenderWidth(), feature->RenderHeight(),
                                     100.0 * feature->RenderWidth() / (std::max)(1u, feature->TargetWidth()))
                            : std::string("--") },
                { "GPU", gpuHeader.name.empty() ? std::string("--") : gpuHeader.name },
                { Lx("FPS base", "FPS base", "FPS base", "FPS база"),
                  generating ? (fgNow.baseMeasured ? StrFmt("%.0f", fgNow.baseFps) : std::string("--"))
                  : finalFps > 0.0 ? StrFmt("%.0f", finalFps) : std::string("--") },
                { Lx("FPS final", "FPS final", "FPS final", "FPS итог"), finalFps > 0.0 ? StrFmt("%.0f", finalFps) : std::string("--") },
                { Lx("Multiplier", "Multiplicador", "Multiplicador", "Множитель"),
                  generating ? IlionDynamicMfg::TimesX(fgNow)
                             : std::string(Lx("Off", "Apagado", "Desligado", "Выкл.")) },
            };
            // Six equal cells, their values in one letter: the largest that fits them all
            const float cell = (b.x - a.x) / 6.f;
            float size = 26.f;
            for (const auto& [name, value] : cells)
                size = (std::min)(size, 26.f * (cell - 30.f) / (std::max)(1.f, Measure(fBrand, 26.f, value.c_str()).x));
            size = (std::max)(size, 16.f);
            for (int i = 0; i < 6; i++)
            {
                const float x = a.x + cell * i;
                if (i > 0)
                    dl->AddLine(P(x, a.y + 12), P(x, b.y - 12), Col(frame), 2.f);
                dl->PushClipRect(P(x + 8, a.y), P(x + cell - 6, b.y), true);
                Text(fUi, 17.f, ImVec2(x + 16, a.y + 10), sand, cells[i][0].c_str());
                Text(fBrand, size, ImVec2(x + 16, a.y + 54 - Measure(fBrand, size, "0").y * 0.5f),
                     i == 2 ? gpuHeader.colour : i == 3 ? ImVec4(1.00f, 0.84f, 0.10f, 1.f) : sand, cells[i][1].c_str());
                dl->PopClipRect();
            }
        }

        // SPUTNIK's controls: ImGui's rectangular widgets (the Industrial skin off), its colours and typeface; restored after
        const ImVec4 sandDim(0.62f, 0.60f, 0.50f, 1.f), well(0.06f, 0.06f, 0.055f, 1.f), wellLit(0.13f, 0.13f, 0.11f, 1.f);
        const std::pair<ImGuiCol, ImVec4> sputnikColours[] = {
            { ImGuiCol_Text, sand },          { ImGuiCol_TextDisabled, sandDim }, { ImGuiCol_FrameBg, well },
            { ImGuiCol_FrameBgHovered, wellLit }, { ImGuiCol_FrameBgActive, wellLit }, { ImGuiCol_Border, sandPlate },
            { ImGuiCol_Button, well },        { ImGuiCol_ButtonHovered, rust },  { ImGuiCol_ButtonActive, rustLit },
            { ImGuiCol_Header, rust },        { ImGuiCol_HeaderHovered, rustLit }, { ImGuiCol_HeaderActive, rust },
            { ImGuiCol_CheckMark, rustLit },  { ImGuiCol_SliderGrab, rust },     { ImGuiCol_SliderGrabActive, rustLit },
            { ImGuiCol_PopupBg, graphite },   { ImGuiCol_ChildBg, ImVec4(0, 0, 0, 0) },
        };
        bool industrialBefore = IlionTheme::industrial;
        const auto pushSputnikStyle = [&](float fontSize)
        {
            industrialBefore = IlionTheme::industrial;
            IlionTheme::industrial = false;
            for (const auto& [slot, colour] : sputnikColours)
                ImGui::PushStyleColor(slot, Tone(colour));
            ImGui::PushFont(fBrand, U(fontSize));
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, Sz(10.f, 8.f));
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, Sz(10.f, 6.f));
            ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 0.f);
            ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, U(1.5f));
            ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 0.f);
            ImGui::PushStyleVar(ImGuiStyleVar_PopupBorderSize, U(1.5f));
            ImGui::PushStyleVar(ImGuiStyleVar_GrabRounding, 0.f);
            ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, Sz(10.f, 6.4f)); // the same grid in the three blocks
        };
        const auto popSputnikStyle = [&]()
        {
            ImGui::PopStyleVar(8);
            ImGui::PopFont();
            ImGui::PopStyleColor((int) std::size(sputnikColours));
            IlionTheme::industrial = industrialBefore;
        };
        // A label centred in its rectangle (the state, INDUSTRIAL, METRICS)
        const auto centredText = [&](ImVec2 a, ImVec2 b, float size, const ImVec4& colour, const char* text)
        {
            const ImVec2 t = Measure(fBrand, size, text);
            Text(fBrand, size, ImVec2((a.x + b.x - t.x) * 0.5f, (a.y + b.y - t.y) * 0.5f), colour, text);
        };

        // The language selector in the title bar, left of the close key (Lx and Tr follow it)
        {
            pushSputnikStyle(15.f);
            ImGui::PushStyleColor(ImGuiCol_FrameBg, Tone(Mix(rust, ImVec4(0, 0, 0, 1), 0.25f)));
            ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, Tone(rustLit));
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, Sz(10.f, 5.f));
            ImGui::SetCursorScreenPos(P(SW - 72 - 190, 13));
            if (ImGui::BeginChild("##SputnikLanguage", Sz(190, 36), ImGuiChildFlags_None, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse))
            {
                ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
                RenderLanguageSelector(config);
            }
            ImGui::EndChild();
            ImGui::PopStyleVar();
            ImGui::PopStyleColor(2);
            popSputnikStyle();
        }

        // The three blocks: an olive plate with the section's name and its real state, its controls beside it in two columns
        const auto block = [&](int index, const char* id, const char* title, float y0, float y1, bool active, const auto& content)
        {
            dl->AddRect(P(16, y0), P(SW - 16, y1), Col(frame), 0.f, 0, 1.5f);
            dl->AddRectFilled(P(24, y0 + 8), P(244, y1 - 8), Col(olive));
            float ty = y0 + 16;
            std::string line;
            for (const char* c = title;; c++)
            {
                if (*c == '\n' || *c == 0)
                {
                    Text(fBrand, 24.f, ImVec2(36, ty), sand, line.c_str());
                    ty += 30;
                    line.clear();
                    if (*c == 0)
                        break;
                }
                else
                    line += *c;
            }
            // The state: on when it really runs (not only selected)
            const char* stateText = active ? Lx("ACTIVE", "ACTIVO", "ATIVO", "АКТИВНО") : Lx("INACTIVE", "INACTIVO", "INATIVO", "НЕАКТИВНО");
            const ImVec2 sa(36, y1 - 44), sb(36 + Measure(fBrand, 15.f, stateText).x + 20, y1 - 18);
            if (active)
                dl->AddRectFilled(P(sa), P(sb), Col(rust));
            else
                dl->AddRect(P(sa), P(sb), Col(sandPlate), 0.f, 0, 1.f);
            centredText(sa, sb, 15.f, sand, stateText);

            PushContentStyle();
            pushSputnikStyle(17.f);
            // SPUTNIK's red for the pilots and accents the reused controls draw in green / yellow (restored after)
            const ImVec4 greenBefore = IlionTheme::ShellPal::Green, yellowBefore = IlionTheme::ShellPal::Yellow,
                         lampBefore = IlionTheme::LampGreen;
            IlionTheme::ShellPal::Green = rustLit;
            IlionTheme::LampGreen = rustLit;
            IlionTheme::ShellPal::Yellow = sand;
            const float inset = 8.f + (std::max)(0.f, y1 - y0 - 16.f - sputnikContent[index]) * 0.5f; // the controls centred in the block
            ImGui::SetCursorScreenPos(P(260, y0 + inset));
            if (ImGui::BeginChild(id, Sz(SW - 32 - 260, y1 - y0 - inset - 4.f),
                                  ImGuiChildFlags_NavFlattened, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse))
            {
                content();
                sputnikContent[index] = ImGui::GetCursorPosY() / S; // its controls' height, for the next frame
            }
            ImGui::EndChild();
            IlionTheme::ShellPal::Green = greenBefore;
            IlionTheme::ShellPal::Yellow = yellowBefore;
            IlionTheme::LampGreen = lampBefore;
            popSputnikStyle();
            PopContentStyle();
        };

        shellSputnik = true;
        const auto fgNow = IlionDynamicMfg::Get();
        const bool upActive = feature != nullptr && feature->IsInited() && !feature->IsFrozen();
        const bool fgActive = !fgNow.backendError && (fgNow.gen == IlionDynamicMfg::Gen::Confirmed || fgNow.gen == IlionDynamicMfg::Gen::Detected);
        const bool latActive = latencyOn;
        constexpr ImGuiTableFlags grid = ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_NoSavedSettings;

        // Upscaling: technology | implementation, FSR 4 model | what runs
        const auto sputnikUpscaling = [&]()
        {
            static const int order[] = { FamFsr4, FamHelix, FamDlss4, FamXess, FamFsr31, FamFsr2, FamFfx };
            const auto catalog = GatherUpscalers(feature);
            if (upFamily < 0 || upFamily >= FamCount || !catalog.present[upFamily])
                upFamily = catalog.current >= 0 ? catalog.current : FamFsr4;
            const bool locked = FfxApiProxy::SrSwitchLocked();
            const auto heading = [&](const char* name)
            {
                ImGui::TableNextColumn();
                ImGui::GetCurrentWindow()->DC.CurrLineTextBaseOffset = 0.0f;
                ImGui::TextDisabled("%s", name);
                ImGui::SetNextItemWidth(-FLT_MIN);
            };

            if (!ImGui::BeginTable("##SputnikUpGrid", 2, grid))
                return;

            heading(Lx("Technology", "Tecnología", "Tecnologia", "Технология"));
            ImGui::BeginDisabled(locked);
            if (IlionTheme::BeginCombo("##HomeFamily", familyNames[upFamily]))
            {
                RaySignInList();
                for (const int family : order)
                    if (catalog.present[family] && ImGui::Selectable(familyNames[family], family == upFamily))
                        upFamily = family;
                ImGui::EndCombo();
            }

            heading(Lx("Implementation", "Implementación", "Implementação", "Реализация"));
            std::string preview = Lx("Choose one", "Elige uno", "Escolha um", "Выберите");
            int previewRank = 0, available = 0;
            for (const auto& v : catalog.variants)
            {
                if (v.family != upFamily)
                    continue;
                available += v.usable ? 1 : 0;
                const int value = v.status.active ? 3 : v.status.loaded ? 2 : v.status.selected ? 1 : 0;
                if (value > previewRank)
                {
                    previewRank = value;
                    preview = v.shortName.empty() ? v.name : v.shortName;
                }
            }
            const ImVec4 activeYellow = Tone(pal::Yellow); // the implementation that runs
            if (IlionTheme::BeginCombo("##HomeVariant", preview.c_str(), 0, previewRank == 3 ? &activeYellow : nullptr))
            {
                UpscalerVariantItems(catalog, upFamily, true);
                ImGui::EndCombo();
            }
            ImGui::EndDisabled();

            // What runs, in the lines the other blocks use: the pilot, then the figures level with its words
            const float h = ImGui::GetTextLineHeight(), indent = h + U(6);
            const auto line = [&](const std::vector<std::pair<std::string, ImVec4>>& parts)
            {
                float width = 0.0f;
                for (const auto& [text, colour] : parts)
                    width += ImGui::CalcTextSize(text.c_str()).x;
                const float room = ImGui::GetContentRegionAvail().x - indent;
                ImGui::PushFont(ImGui::GetFont(), std::floor(ImGui::GetFontSize() * std::clamp(room / (std::max)(width, 1.0f), 0.6f, 1.0f)));
                ImGui::SetCursorPosX(ImGui::GetCursorPosX() + indent);
                bool first = true;
                for (const auto& [text, colour] : parts)
                {
                    if (text.empty())
                        continue;
                    if (!first)
                        ImGui::SameLine(0.0f, 0.0f);
                    first = false;
                    ImGui::TextColored(Tone(colour), "%s", text.c_str());
                }
                ImGui::PopFont();
            };
            const auto facts = [&]()
            {
                const int rank = FamilyRank(catalog, upFamily);
                const ImVec2 p = ImGui::GetCursorScreenPos();
                ShellLedAt(ImGui::GetWindowDrawList(), ImVec2(p.x + h * 0.5f, p.y + h * 0.5f), h * 0.22f, LedOfRank(rank));
                line({ { rank == 3   ? Lx("Loaded and active", "Cargado y activo", "Carregado e ativo", "Загружен и активен")
                         : rank == 2 ? Lx("Loaded", "Cargado", "Carregado", "Загружен")
                         : rank == 1 && RayUpscales() ? RayUpscalesText()
                         : rank == 1 ? Lx("Chosen, not running yet", "Elegido, aún sin ejecutarse", "Escolhido, ainda não em execução",
                                          "Выбран, ещё не работает")
                                     : Lx("Not in use", "Sin usar", "Sem uso", "Не используется"),
                         sand },
                       { "  ·  ", pal::Text2 },
                       { available == 1 ? std::string(Lx("1 implementation available", "1 implementación disponible", "1 implementação disponível",
                                                         "доступна 1 реализация"))
                                        : StrFmt("%d %s", available, Lx("implementations available", "implementaciones disponibles",
                                                                        "implementações disponíveis", "доступных реализаций")),
                         pal::Text2 } });
                if (!upActive || feature->RenderWidth() == 0)
                {
                    if (RayUpscales())
                        line({ { RaySignText(), pal::Yellow } });
                    else
                        line({ { Lx("No upscaler is running now", "Ningún escalador en marcha ahora", "Nenhum upscaler em execução agora",
                                "Апскейлер сейчас не работает"),
                             pal::Text2 } });
                    return;
                }
                const float factor = (float) feature->TargetWidth() / feature->RenderWidth();
                line({ { UpscalerLabel(feature), sand },
                       { "  ·  ", pal::Text2 },
                       { StrFmt("%ux%u", feature->RenderWidth(), feature->RenderHeight()), pal::Text },
                       { " -> ", pal::Text2 },
                       { StrFmt("%ux%u", feature->TargetWidth(), feature->TargetHeight()), IlionTheme::InfoCyan } });
                double sum = 0.0;
                int valid = 0;
                const auto& times = state.upscaleTimes;
                for (size_t k = times.size() > 60 ? times.size() - 60 : 0; state.UpscalerTimed() && k < times.size(); k++)
                    if (times[k] > 0.0)
                        sum += times[k], valid++;
                line({ { std::string(Lx("Factor", "Factor", "Fator", "Фактор")) + " ", pal::Text2 },
                       { StrFmt("%.2fx", factor), pal::Text },
                       { "  ·  ", pal::Text2 },
                       { StrFmt("%.0f%%", 100.0f / (factor * factor)), pal::Text },
                       { std::string(" ") + Lx("of the pixels", "de los píxeles", "dos pixels", "пикселей"), pal::Text2 },
                       { valid > 0 ? std::string("  ·  ") + Lx("upscaler", "escalador", "upscaler", "апскейлер") + " " : std::string(), pal::Text2 },
                       { valid > 0 ? StrFmt("%.2f ms", sum / valid) : std::string(), pal::Text } });
            };

            // The FSR 4 model only exists with FSR 4: without it the state takes its place
            ImGui::TableNextColumn();
            ImGui::GetCurrentWindow()->DC.CurrLineTextBaseOffset = 0.0f;
            const float before = ImGui::GetCursorPosY();
            RenderFsr4ModelControls(feature != nullptr ? feature->GetUpscalerType() : Upscaler::Reset, feature, 1.0f);
            if (ImGui::GetCursorPosY() > before)
                ImGui::TableNextColumn();
            ImGui::GetCurrentWindow()->DC.CurrLineTextBaseOffset = 0.0f;
            ImGui::TextDisabled("%s", Lx("State", "Estado", "Estado", "Состояние"));
            facts();
            ImGui::EndTable();

            DrawD4rWarning();
            if (locked)
                Label(Tr("It can't be changed while a benchmark is running."), pal::Yellow, 15.f);
            ApplyState(Q(ImGui::GetCursorScreenPos()));
        };

        // Frame generation: input | generator, multiplier and switch | what runs
        const auto sputnikFrameGen = [&]()
        {
            fgSelectorsOnly = shellFgInstrumentsApart = true;
            RenderFrameGenerationSelection(ctx);
            fgSelectorsOnly = shellFgInstrumentsApart = false;
            ImGui::SetCursorPosY(ImGui::GetCursorPosY() - ImGui::GetStyle().ItemSpacing.y); // the two tables read as one
            if (!ImGui::BeginTable("##SputnikFgGrid", 2, grid))
                return;
            for (const int part : { 1, 2 })
            {
                ImGui::TableNextColumn();
                fgQuickPart = part;
                RenderFgQuickControls(ctx);
            }
            fgQuickPart = 0;
            ImGui::EndTable();
        };

        // The three blocks of one height: that of the tallest, unless one grows much more than the others
        const auto need = [&](int i) { return std::ceil(sputnikContent[i]) + 20.f; };
        const float common = (std::min)((std::max)({ need(0), need(1), need(2) }), 256.f);
        const auto blockHeight = [&](int i) { return (std::max)(common, need(i)); };
        float by = 166;
        block(0, "##SputnikUp", Lx("UPSCALING", "ESCALADO", "ESCALA", "МАСШТАБ"), by, by + blockHeight(0), upActive || RayUpscales(), sputnikUpscaling);
        by += blockHeight(0) + 12;
        block(1, "##SputnikFg", "FRAME\nGENERATION", by, by + blockHeight(1), fgActive, sputnikFrameGen);
        by += blockHeight(1) + 12;
        block(2, "##SputnikLat", Lx("LATENCY", "LATENCIA", "LATÊNCIA", "ЗАДЕРЖКА"), by, by + blockHeight(2), latActive,
              [&]() { RenderLowLatencySettings(ctx); });
        by += blockHeight(2);
        // the window's height for the next frame: blocks, the notice line, the footer
        const float footer = by + 28;
        sputnikH = std::ceil(footer + 16 + 62 + 16);
        shellSputnik = false;

        // The three keys of the footer share its height; METRICS and INDUSTRIAL are of one size, on the blocks' edges
        const auto bigKey = [&](const char* id, const char* label, ImVec2 a, ImVec2 b, const ImVec4& bg, const ImVec4& fg) -> bool
        {
            At(a.x, a.y);
            const bool pressed = ImGui::InvisibleButton(id, Sz(b.x - a.x, b.y - a.y));
            const ImVec4 fill = ImGui::IsItemHovered() ? Mix(bg, ImVec4(1, 1, 1, 1), 0.10f) : bg;
            dl->AddRectFilled(P(a), P(b), Col(fill));
            const ImVec2 t = Measure(fBrand, 30.f, label);
            Text(fBrand, 30.f, ImVec2((a.x + b.x - t.x) * 0.5f, (a.y + b.y - t.y) * 0.5f), fg, label);
            return pressed;
        };
        dl->AddLine(P(0, footer), P(SW, footer), Col(frame), 1.f);
        if (bigKey("##SputnikSave", Lx("SAVE", "GUARDAR", "SALVAR", "СОХРАНИТЬ"), ImVec2(SW * 0.5f - 260, footer + 16), ImVec2(SW * 0.5f + 260, footer + 78),
                   rust, sand))
            SaveSettingsNow();
        DrawSaveFlash();
        constexpr float side = 200.f;
        {
            // Back to the Industrial presentation, settings kept: small, in the bottom right corner
            const char* back = "INDUSTRIAL";
            const ImVec2 ia(SW - 16 - side, footer + 26), ib(SW - 16, footer + 68);
            At(ia.x, ia.y);
            const bool pressed = ImGui::InvisibleButton("##SputnikIndustrial", Sz(side, ib.y - ia.y));
            dl->AddRectFilled(P(ia), P(ib), Col(ImGui::IsItemHovered() ? Mix(sandPlate, ImVec4(1, 1, 1, 1), 0.1f) : sandPlate));
            centredText(ia, ib, 17.f, dark, back);
            if (pressed)
            {
                config->MenuUiPresentation = std::string("full");
                config->SaveMenuPreferences();
            }
        }

        {
            // The performance overlay on / off (the same setting as Home's switch): red when it is on
            const char* metrics = Lx("METRICS", "MÉTRICAS", "MÉTRICAS", "МЕТРИКИ");
            const bool on = config->ShowFps.value_or_default();
            const ImVec2 ma(16, footer + 26), mb(16 + side, footer + 68);
            At(ma.x, ma.y);
            if (ImGui::InvisibleButton("##SputnikMetrics", Sz(side, mb.y - ma.y)))
                config->ShowFps = !on;
            const bool hov = ImGui::IsItemHovered();
            if (on)
                dl->AddRectFilled(P(ma), P(mb), Col(hov ? rustLit : rust));
            else
                dl->AddRect(P(ma), P(mb), Col(hov ? sand : sandPlate), 0.f, 0, 1.5f);
            centredText(ma, mb, 17.f, sand, metrics);
        }

        // A frame generation change needs a restart: said here, as the Full presentation says it
        if (FgNeedsRestart())
            Text(fBrand, 15.f, ImVec2(16, by + 6), rustLit,
                 Lx("Apply and restart the game to use the new frame generation", "Aplica y reinicia el juego para usar la nueva generación de fotogramas",
                    "Aplique e reinicie o jogo para usar a nova geração de quadros", "Примените и перезапустите игру для новой генерации кадров"));
        ApplyState(ImVec2(SW - 416, by + 6), 400);

        ImGui::End();
        ImGui::PopStyleColor(2);
        return;
    }

    // Sidebar ------------------------------------------------------------------------------------------------------
    static int beforeGpuTuning = 0;
    const bool wide = config->MenuSidebarWide.value_or_default();
    const float side = wide ? 260.f : 112.f;
    if (design == 0 && !compact)
    {
        dl->AddRectFilled(P(0, 0), P(side, H), Col(ImVec4(0.025f, 0.03f, 0.028f, 1)), U(6.0f), ImDrawFlags_RoundCornersLeft);
        float y = 70;
        // ILION Perfiles: nine modules; the items shrink to the room above the footer (104 apart while they fit)
        int navShown = 0;
        for (int i = 0; i < kSectionCount; i++)
            navShown += sectionShown(i) ? 1 : 0;
        const float step = (std::min)(104.f, std::floor((H - 84.f - 70.f + 8.f) / (float) (std::max)(navShown, 1)));
        const float itemH = step - 8.f;

        for (const int i : kFullNavOrder)
        {
            if (!sectionShown(i))
                continue; // the next one takes its place: no gap

            const ImVec2 p(8, y), q(side - 8, y + itemH);
            At(p.x, p.y);
            ImGui::PushID(i);
            if (ImGui::InvisibleButton("nav", Sz(q.x - p.x, q.y - p.y)))
            {
                if (gpuTuningShown && i == kGpuTuningSection && section != i)
                    beforeGpuTuning = section;
                section = i;
            }
            const bool hov = ImGui::IsItemHovered();
            if (hov && !wide)
            {
                ImGui::PushFont(fUi, U(Fs(17.f)));
                ImGui::SetTooltip("%s", kSections[i].name[li]);
                ImGui::PopFont();
            }
            ImGui::PopID();

            const bool sel = section == i;
            const ImVec4 top = sel ? ImVec4(0.11f, 0.075f, 0.04f, 1) : (hov ? pal::PanelHi : pal::Panel);
            const ImVec4 bottom = Mix(top, ImVec4(0, 0, 0, 1), 0.4f);
            dl->AddRectFilledMultiColor(P(p), P(q), Col(top), Col(top), Col(bottom), Col(bottom));
            if (sel)
                for (int k = 4; k >= 1; k--)
                    dl->AddRect(P(p.x - k, p.y - k), P(q.x + k, q.y + k), Col(pal::Orange, 0.07f * (5 - k) * IlionTheme::shellGlow), U(7.f), 0, 1.f);
            dl->AddRect(P(p), P(q), Col(sel ? pal::Orange : pal::Line), U(6.f), 0, sel ? U(2.f) : 1.f);
            const ImU32 ic = Col(sel ? pal::Orange : (hov ? pal::Text : pal::Text2));

            if (wide)
            {
                // The full name when it fits, else smaller, else the short one of the compact bar
                Icon(IconOf(i), ImVec2(p.x + 40, p.y + itemH * 0.5f), 34.f, ic);
                const float room = q.x - p.x - 74 - 10;
                const char* name = kSections[i].name[li];
                float fs = 18.f;
                while (fs > 14.f && Measure(fUi, fs, name).x > room)
                    fs -= 1.f;
                if (Measure(fUi, fs, name).x > room)
                {
                    name = kSections[i].caps[li];
                    fs = 16.f;
                    while (fs > 11.f && Measure(fUi, fs, name).x > room)
                        fs -= 1.f;
                }
                const ImVec2 ts = Measure(fUi, fs, name);
                Text(fUi, fs, ImVec2(p.x + 74, p.y + itemH * 0.5f - ts.y * 0.5f), sel ? pal::Orange : pal::Text, name);
            }
            else
            {
                Icon(IconOf(i), ImVec2((p.x + q.x) * 0.5f, p.y + itemH * 0.4f), 34.f, ic);
                const char* caps = kSections[i].caps[li];
                float fs = 16.f;
                while (fs > 11.f && Measure(fUi, fs, caps).x > q.x - p.x - 8)
                    fs -= 1.f;
                const ImVec2 ts = Measure(fUi, fs, caps);
                Text(fUi, fs, ImVec2((p.x + q.x - ts.x) * 0.5f, p.y + itemH * 0.69f), sel ? pal::Orange : pal::Text, caps);
            }

            // Activity pilot, apart from the selection
            if (sectionLed[i] != Led::Off)
                LedAt(dl, ImVec2(q.x - 14, p.y + 14), 5.f, sectionLed[i]);
            y += step;
        }

        // Expand / collapse: the user's choice, kept in the ini; it never opens by itself
        // Attribution: ILION is a fork of OptiScaler (its licence and credits are unchanged, see the package)
        {
            const char* fork = "OptiScaler Fork";
            const ImVec2 ts = Measure(fUi, 12.f, fork);
            Text(fUi, 12.f, ImVec2((side - ts.x) * 0.5f, H - 74), pal::Dim, fork);
        }

        At(8, H - 54);
        if (Button("##wide", wide ? Lx("«  Collapse", "«  Contraer", "«  Recolher", "«  Свернуть") : "»", ImVec2(side - 16, 40)))
        {
            config->MenuSidebarWide = !wide;
            config->SaveMenuPreferences();
        }
    }

    {
        IlionTheme::Tiles::offOn[0] = Lx("Off", "Apagado", "Desligado", "Выкл.");
        IlionTheme::Tiles::offOn[1] = Lx("On", "Activado", "Ligado", "Вкл.");
    }
    const float x0 = design == 3 ? 24.f : design != 0 ? 148.f : side + 16, x1 = design == 3 ? W - 24 : design != 0 ? W - 344 : W - 18;
    const float foot = design == 3 ? 40.f : design != 0 ? 62.f : 98.f; // room of the footer
    float designTop = 100.f; // where the page starts in the new designs, under the header
#include "ilion_design.inl"

    // Top strip: brand, the game and what it runs at ---------------------------------------------------------------
    if (design == 0 && !compact)
    {
        Text(fBrand, 46.f, ImVec2(20 + side, 4), pal::Green, "ILION");
        for (int i = 1; i <= 3; i++)
            dl->AddText(fBrand, U(46.f), P(20 + side, 4), Col(pal::Green, 0.06f), "ILION");
        const float brandW = Measure(fBrand, 46.f, "ILION").x;
        Text(fUi, 14.f, ImVec2(24 + side, 54), pal::Text2, "C O N T R O L   S Y S T E M");
        Text(fUi, 16.f, ImVec2(20 + side + brandW + 22, 14), pal::Dim, (std::string("v") + BuildInfo::IlionVersion()).c_str());
        {
            // ILION v1.4.1.1: SPUTNIK, a small rust key left of the language selector (16 apart); it changes the
            // presentation only
            const float kw = Measure(fBrand, 13.f, "SPUTNIK").x + 18;
            const ImVec2 ka(x1 - 240 - 16 - kw, 20), kb(x1 - 240 - 16, 42);
            // The header's notices area is drawn over this place later: the key reads the mouse over its own rectangle
            const bool hov = ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows | ImGuiHoveredFlags_AllowWhenBlockedByActiveItem) &&
                             ImGui::IsMouseHoveringRect(P(ka), P(kb), false) && !ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId);
            const bool pressed = hov && ImGui::IsMouseReleased(ImGuiMouseButton_Left);
            dl->AddRectFilled(P(ka), P(kb), Col(hov ? ImVec4(0.66f, 0.21f, 0.15f, 1.f) : ImVec4(0.55f, 0.16f, 0.12f, 1.f)), U(2.f));
            Text(fBrand, 13.f, ImVec2(ka.x + 9, ka.y + 2), ImVec4(0.92f, 0.87f, 0.74f, 1.f), "SPUTNIK");
            if (pressed)
            {
                config->MenuUiPresentation = std::string("sputnik");
                config->SaveMenuPreferences();
            }
        }

        // ILION 1.5.5: TOCHKA, in the middle of the free part of the strip; at its right end while there are notices
        const float stripLeft = 20 + side + brandW + 22 + Measure(fUi, 16.f, (std::string("v") + BuildInfo::IlionVersion()).c_str()).x + 20;
        const float stripRight = x1 - 240 - 16 - (Measure(fBrand, 13.f, "SPUTNIK").x + 18) - 20;
        const bool notices = state.nvngxIniDetected || (ctx.versionStatus.completed && ctx.versionStatus.updateAvailable && !ctx.versionStatus.latestTag.empty());
        const float tochkaX = TochkaLink(notices ? stripRight - 250 : stripLeft, stripRight, 38, 40, 19.f, pal::Yellow, pal::Text);

        // Update and config notices of the classic header, in the free part of the strip
        PushContentStyle();
        ImGui::PushFont(fUi, U(15.f));
        if (BeginArea("##ShellNotices", ImVec2(x0 + 360, 6), ImVec2(notices ? tochkaX - 12 : x1 - 250, 74)))
            RenderMainMenuHeaderMessages(ctx);
        ImGui::EndChild();

        // Language of the menu, the same list as before
        if (BeginArea("##ShellLanguage", ImVec2(x1 - 240, 14), ImVec2(x1, 70)))
        {
            PushComboStyle();
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, Sz(10.f, 8.f));
            RenderLanguageSelector(config);
            ImGui::PopStyleVar();
            PopComboStyle();
        }
        ImGui::EndChild();
        ImGui::PopFont();
        PopContentStyle();

        const ImVec2 a(x0, 78), b(x1, 238);
        PanelRect(a, b);
        const float fx = (std::max)(a.x + 560, b.x - 600);
        for (float x = a.x + 420; IlionTheme::shellDecor && x < fx - 40; x += 14)
            dl->AddLine(P(x, a.y + 1), P(x - 60, b.y - 1), Col(pal::Line, 0.45f), 1.f);

        // ILION Advisor's module: the centre of the header, between the game and the figures
        const float advX0 = a.x + std::clamp((fx - 40 - a.x) * 0.40f, 300.f, 420.f);
        const float advX1 = fx - 34;

        const char* currentGameLabel = Lx("CURRENT GAME", "JUEGO ACTUAL", "JOGO ATUAL", "ТЕКУЩАЯ ИГРА");
        Text(fUi, 16.f, ImVec2(a.x + 22, a.y + 18), pal::Yellow, currentGameLabel);
        const std::string game = !state.gameName.empty() ? state.gameName : state.gameExe;
        // ILION v1.4.0: where the left column's content really ends (label, game name as drawn, API · ILION ACTIVE)
        float leftEnd = a.x + 22 + Measure(fUi, 16.f, currentGameLabel).x;
        {
            const char* shownGame = game.empty() ? "-" : game.c_str();
            const float room = advX0 - 14 - (a.x + 22);
            float gs = 44.f;
            while (gs > 26.f && Measure(fUi, gs, shownGame).x > room)
                gs -= 2.f;
            dl->PushClipRect(P(a.x, a.y), P(advX0 - 10, b.y), true);
            Text(fUi, gs, ImVec2(a.x + 22, a.y + 40 + (44.f - gs) * 0.5f), pal::Text, shownGame);
            dl->PopClipRect();
            leftEnd = (std::max)(leftEnd, (std::min)(a.x + 22 + Measure(fUi, gs, shownGame).x, advX0 - 10));
        }

        std::string api = ApiName(state.api);
        if (IdentifyGpu::gameUsesDxvk())
            api += " (DXVK)";
        else if (IdentifyGpu::gameUsesVkd3dProton())
            api += " (VKD3D)";
        Text(fUi, 20.f, ImVec2(a.x + 22, a.y + 108), pal::Text2, api.c_str());
        const float sep = a.x + 22 + Measure(fUi, 20.f, api.c_str()).x + 18;
        dl->AddLine(P(sep, a.y + 110), P(sep, a.y + 130), Col(pal::Line), 1.f);
        // The menu is drawn by ILION inside the game: ILION is running
        // ILION Advisor: facts once a second while the menu is open, the suggestion changes only after holding 5 s
        advisorUpdate();

        // ILION AL DÍA / ILION TERMINAL in the box Advisor used (its facts are still gathered above). ILION v1.4.0: the
        // same box (same width and height), centred in the real space between the end of the left column and the FPS
        // figure (drawn from fx - 4). It only moves left, and keeps at least 14 px from the left column's content
        const char* activeLabel = Lx("ILION ACTIVE", "ILION ACTIVO", "ILION ATIVO", "ILION АКТИВЕН");
        leftEnd = (std::max)(leftEnd, sep + 44 + Measure(fUi, 20.f, activeLabel).x);
        const float boxW = advX1 - advX0;
        const float rightStart = fx - 4;
        const float centred = leftEnd + ((rightStart - leftEnd) - boxW) * 0.5f;
        const float boxX0 = (std::min)(advX0, (std::max)(centred, leftEnd + 14));
        if (boxW > 200)
            HomePanel::Draw(dl, P(boxX0, a.y + 10), P(boxX0 + boxW, b.y - 10), ctx.frameTime);

        // The diagnosis: hardware, the six answers with their level, reasons and warnings. It changes nothing
        advisorDiagnosis();

        // The pilot centred on the line of its text, its glow clear of the letters
        const float activeY = a.y + 108 + Measure(fUi, 20.f, "I").y * 0.5f;
        LedAt(dl, ImVec2(sep + 24, activeY), 6.f, Led::Green);
        Text(fUi, 20.f, ImVec2(sep + 44, a.y + 108), pal::Green, activeLabel);

        // FPS and frame time measured by ILION in this game
        const double ft = ctx.frameTime;
        const bool measured = std::isfinite(ft) && ft > 0.0;
        Text(fUi, 18.f, ImVec2(fx, a.y + 16), pal::Text2, "FPS");
        // The FPS figure in the colour of its band (the same counter, no smoothing added)
        const double fpsNow = measured ? 1000.0 / ft : 0.0;
        const ImVec4 fpsColour = !measured ? pal::Text : IlionTheme::FpsBand(fpsNow); // the shared criterion
        Text(fUi, 64.f, ImVec2(fx - 4, a.y + 34), fpsColour, measured ? StrFmt("%.0f", fpsNow).c_str() : "-");
        Text(fUi, 16.f, ImVec2(fx, a.y + 110), pal::Text2, "Frame Time");
        const std::string ftText = measured ? StrFmt("%.1f ms", ft) : std::string("-");
        Text(fUi, 16.f, ImVec2(fx + (IlionTheme::letter > 1.0f ? 106 : 92), a.y + 110), pal::Green, ftText.c_str());
        const float gauge = measured ? (float) std::clamp(ft / 33.3, 0.0, 1.0) : 0.0f;
        dl->AddRectFilled(P(fx, a.y + 138), P(fx + 130, a.y + 142), Col(pal::Line));
        dl->AddRectFilled(P(fx, a.y + 138), P(fx + 130 * gauge, a.y + 142), Col(pal::Green));
        Text(fUi, 13.f, ImVec2(fx, a.y + 146), pal::Dim, Lx("measured by ILION", "medido por ILION", "medido pelo ILION", "измерено ILION"));

        // Frame time graph: the last 120 frames
        const ImVec2 ga(fx + 190, a.y + 20), gb(b.x - 22, a.y + 108);
        dl->AddRect(P(ga), P(gb), Col(pal::Line));
        const auto& times = state.frameTimes;
        const size_t count = (std::min)(times.size(), (size_t) 120);
        double top = 33.3;
        for (size_t i = times.size() - count; i < times.size(); i++)
            top = (std::max)(top, times[i]);
        top = std::ceil(top);
        Text(fUi, 14.f, ImVec2(ga.x - 26, ga.y - 2), pal::Text2, StrFmt("%.0f", top).c_str());
        Text(fUi, 14.f, ImVec2(ga.x - 26, ga.y + 36), pal::Text2, StrFmt("%.0f", top * 0.5).c_str());
        Text(fUi, 14.f, ImVec2(ga.x - 18, gb.y - 14), pal::Text2, "0");
        Text(fUi, 22.f, ImVec2(gb.x - Measure(fUi, 22.f, ftText.c_str()).x, a.y - 1), pal::Green, ftText.c_str());

        if (count > 1)
        {
            ImVec2 pts[120];
            for (size_t i = 0; i < count; i++)
            {
                const double v = std::clamp(times[times.size() - count + i], 0.0, top);
                pts[i] = P(ga.x + (gb.x - ga.x) * i / (float) (count - 1), gb.y - (gb.y - ga.y) * (float) (v / top));
            }
            dl->AddPolyline(pts, (int) count, Col(pal::Green), 0, U(1.6f));
        }

        // Hardware: what HWiNFO or Afterburner report (the readings of the overlay), RAM from Windows
        const auto snapshot = HwTelemetry::Get();
        const bool stale = snapshot.polledTick == 0 || GetTickCount64() - snapshot.polledTick > 5000;
        const auto reading = [&](HwTelemetry::Metric metric) -> const HwTelemetry::Value*
        {
            const auto& v = snapshot.values[metric];
            return !stale && v.valid ? &v : nullptr;
        };

        const MEMORYSTATUSEX& memory = SystemMemory();

        const auto* gpu = reading(HwTelemetry::GpuUsage);
        const auto* cpu = reading(HwTelemetry::CpuUsage);
        const auto* vramUsed = reading(HwTelemetry::VramUsed);
        const auto* vramTotal = reading(HwTelemetry::VramTotal);
        const std::string ram = memory.ullTotalPhys == 0 ? std::string("-")
                                                         : StrFmt("%.1f/%.0f GB",
                                                                  (memory.ullTotalPhys - memory.ullAvailPhys) / 1073741824.0,
                                                                  memory.ullTotalPhys / 1073741824.0);
        const std::string head = StrFmt("GPU %s  |  CPU %s  |  VRAM ", gpu != nullptr ? StrFmt("%.0f%%", gpu->value).c_str() : "-",
                                        cpu != nullptr ? StrFmt("%.0f%%", cpu->value).c_str() : "-");
        const std::string usedText = vramUsed == nullptr ? std::string("-") : StrFmt("%.1f", vramUsed->value / 1024.0f);
        const std::string totalText = vramUsed == nullptr ? std::string() : vramTotal != nullptr ? StrFmt("/%.0f GB", vramTotal->value / 1024.0f) : std::string(" GB");
        const std::string tail = StrFmt("  |  RAM %s", ram.c_str());

        // The VRAM in use: white under 8 GB, yellow up to 12, electric blue up to 16, red above
        const float usedGb = vramUsed != nullptr ? vramUsed->value / 1024.0f : 0.0f;
        const ImVec4 vramColour = vramUsed == nullptr ? pal::Text2
                                  : usedGb < 8.0f     ? pal::Text
                                  : usedGb <= 12.0f   ? pal::Yellow
                                  : usedGb <= 16.0f   ? ImVec4(0.25f, 0.70f, 1.00f, 1.f)
                                                      : pal::Red;
        // Inside the panel also with the bigger letter of Clean Olive
        float size = 15.f;
        while (size > 11.f && Measure(fUi, size, (head + usedText + totalText + tail).c_str()).x > gb.x - ga.x)
            size -= 0.25f;
        float hx = ga.x;
        Text(fUi, size, ImVec2(hx, a.y + 124), pal::Text2, head.c_str());
        hx += Measure(fUi, size, head.c_str()).x;
        Text(fUi, size, ImVec2(hx, a.y + 124), vramColour, usedText.c_str());
        hx += Measure(fUi, size, usedText.c_str()).x;
        Text(fUi, size, ImVec2(hx, a.y + 124), pal::Text2, (totalText + tail).c_str());
    }

    // Section header with the interface mode -----------------------------------------------------------------------
    const Section& sec = kSections[section];
    if (design == 0 && !compact)
    {
        // A low band: icon, name and what the section is for on one line
        const ImVec2 a(x0, 252), b(x1, 302);
        PanelRect(a, b);
        Icon(IconOf(section), ImVec2(a.x + 30, a.y + 25), 28.f, Col(pal::Green));
        Text(fBrand, 26.f, ImVec2(a.x + 58, a.y + 9), pal::Green, sec.caps[li]);
        const float subX = a.x + 58 + Measure(fBrand, 26.f, sec.caps[li]).x + 22;
        dl->AddLine(P(subX - 11, a.y + 15), P(subX - 11, a.y + 35), Col(pal::Line), 1.f);

        // ILION v1.4.1: on every tab, against the band's right edge, what doesn't change between tabs: the GPU (in its
        // maker's colour), the resolution (the internal one plain, the final one cyan, as Home shows them) and the
        // driver. The section's subtitle keeps the room left of it; a narrow window shows the subtitle alone
        const auto& gpuHeader = HeaderGpu();
        std::vector<std::vector<HeaderPiece>> facts;
        if (!gpuHeader.name.empty())
            facts.push_back({ { "GPU ", pal::Text2 }, { gpuHeader.name, gpuHeader.colour } });

        if (feature != nullptr && feature->IsInited() && !feature->IsFrozen() && feature->RenderWidth() > 0)
            facts.push_back({ { StrFmt("%ux%u", feature->RenderWidth(), feature->RenderHeight()), pal::Text },
                              { " -> ", pal::Text2 },
                              { StrFmt("%ux%u", feature->TargetWidth(), feature->TargetHeight()), IlionTheme::InfoCyan } });
        else if (state.currentSwapchainDesc.BufferDesc.Width > 0)
            facts.push_back({ { StrFmt("%ux%u", state.currentSwapchainDesc.BufferDesc.Width, state.currentSwapchainDesc.BufferDesc.Height),
                                IlionTheme::InfoCyan } });

        if (!gpuHeader.driver.empty())
            facts.push_back({ { std::string(Lx("Driver ", "Driver ", "Driver ", "Драйвер ")), pal::Text2 }, { gpuHeader.driver, pal::Text } });

        const float factsRight = b.x - 18;
        const float factsLeft = HeaderFacts(fUi, 17.f, factsRight, a.y + 15, a.y + 15, a.y + 35, facts, false);
        const bool showFacts = !facts.empty() && factsLeft - 22.f > subX + 160.f;

        dl->PushClipRect(P(subX, a.y), P(showFacts ? factsLeft - 22.f : b.x - 12, b.y), true);
        Text(fUi, 17.f, ImVec2(subX, a.y + 15), pal::Text2, sec.sub[li]);
        dl->PopClipRect();

        if (showFacts)
            HeaderFacts(fUi, 17.f, factsRight, a.y + 15, a.y + 15, a.y + 35, facts, true);
    }

    const ImVec2 a(x0, design != 0 ? designTop + (section == 1 ? 60.f : 0.f) : 316.f), b(x1, H - (design != 0 ? 27.f : 16.f));

    // INFO ILION: the tips of the info line and the two buttons of the classic footer
    const auto infoBar = [&](ImVec2 ia, ImVec2 ib)
    {
        if (design != 0)
        {
            DesignFooter(ia, ib);
            return;
        }
        PanelRect(ia, ib);
        const float midY = ia.y + (ib.y - ia.y) * 0.5f;
        const bool on = config->IlionInfoLine.value_or_default();
        Icon(8, ImVec2(ia.x + 34, midY), 26.f, Col(pal::Yellow));

        At(ia.x + 60, ia.y + 6);
        if (ImGui::InvisibleButton("##InfoOnOff", Sz(Measure(fUi, 19.f, "INFO ILION").x + 50, 30)))
        {
            config->IlionInfoLine = !on;
            config->SaveMenuPreferences();
        }
        if (ImGui::IsItemHovered())
        {
            ImGui::PushFont(fUi, U(16.f));
            WrappedTooltip("%s", Tr("INFO ILION: short tips about the technologies ILION uses.\nOFF stops the line and its animation."));
            ImGui::PopFont();
        }
        Text(fUi, 19.f, ImVec2(ia.x + 66, ia.y + 9), pal::Yellow, on ? "INFO ILION" : "INFO ILION  (OFF)");

        const float buttons = 110 + 12 + 160 + 12 + 130;
        // The line advances its own animation with every draw: once a frame, so two calls can't mix two messages
        static int infoFrame = -1;
        const bool drawLine = infoFrame != ImGui::GetFrameCount();
        infoFrame = ImGui::GetFrameCount();
        IlionInfo::flatText = true;
        if (drawLine)
            IlionInfo::Draw(dl, P(ia.x + 66, ia.y + 38), P(ib.x - buttons - 40, ia.y + 72), on, fUi, std::floor(U(17.f)), &Ilion::Tr,
                        Tone(pal::Text), Tone(pal::Yellow), Tone(pal::Bg), Tone(pal::Line));

        // The Wiki of OptiScaler, as the footer of the classic menu had it
        At(ib.x - buttons - 20, midY - 22);
        if (Button("##ShellWiki", "Wiki", ImVec2(110, 44)))
            ImGui::GetPlatformIO().Platform_OpenInShellFn(ImGui::GetCurrentContext(), "https://github.com/optiscaler/OptiScaler/wiki");
        At(ib.x - 160 - 12 - 130 - 20, midY - 22);
        if (Button("##ShellSave", Tr("Save Settings"), ImVec2(160, 44)))
            SaveSettingsNow();
        DrawSaveFlash();
        At(ib.x - 130 - 20, midY - 22);
        if (Button("##ShellClose", Tr("Close"), ImVec2(130, 44)))
            CloseMainMenu(io);
    };

    // Content of a tab of the classic menu inside a panel, in the palette of the new interface
    const auto tabPanel = [&](int tab, ImVec2 c, ImVec2 d, const char* id, const ShellLayout* layout, int flow)
    {
        // The new designs: the cards straight on the window, no panel around them
        if (design == 0)
            PanelRect(c, d);
        const float inset = design != 0 ? 0.f : 12.f;
        PushContentStyle();
        ImGui::PushFont(fUi, U(Fs(17.f)));
        if (BeginArea(id, ImVec2(c.x + inset, c.y + inset), ImVec2(d.x - inset, d.y - inset)))
        {
            // Controls of a proportionate length where a tab keeps one column
            ImGui::PushItemWidth((std::min)(ImGui::GetContentRegionAvail().x * 0.55f, U(460.f)));
            const bool dense = layout == &lStatus || layout == &lCompat || layout == &lLog;
            if (dense)
            {
                ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, Sz(10.f, 5.f));
                ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, Sz(9.f, 5.f));
                ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, Sz(14.f, 10.f));
            }
            RenderMenuTabBody(ctx, tab, true, layout, flow);
            if (dense)
                ImGui::PopStyleVar(3);
            ImGui::PopItemWidth();
        }
        ImGui::EndChild();
        ImGui::PopFont();
        PopContentStyle();
    };

#include "ilion_design_pages.inl"
#include "ilion_industrial.inl"
#include "ilion_compact.inl"

    // Sections ------------------------------------------------------------------------------------------------------
    IlionTheme::drawnPage = kSections[section].name[0];
    if (gpuTuningShown && section == kGpuTuningSection)
    {
        const ImVec2 end(b.x, b.y - (design == 3 ? foot : 0.f)); // the white style has the machine at its foot
        PanelRect(a, end);
        PushContentStyle();
        ImGui::PushFont(fUi, U(Fs(17.f)));
        if (BeginArea("##IlionGpuTuningBody", ImVec2(a.x + 12, a.y + 12), ImVec2(end.x - 12, end.y - 12)))
        {
            const auto access = DrawAmdGpuWarning();
            if (access == AmdGpuAccess::Allowed)
                DrawGpuTuning();
            else if (access == AmdGpuAccess::Cancelled)
                section = beforeGpuTuning;
        }
        ImGui::EndChild();
        ImGui::PopFont();
        PopContentStyle();
    }
    else if (design != 0 && section == 0)
    {
        HomePage(a, ImVec2(b.x, b.y - foot));
        infoBar(a, b);
    }
    else if (design != 0 && section == 1 && (UpscalingTabs(ImVec2(a.x, a.y - 60)), !designAdvanced[1]))
    {
        if (upscalingTab == 1)
            ResolutionPage(a, ImVec2(b.x, b.y - foot));
        else
            UpscalingPage(a, ImVec2(b.x, b.y - foot));
        infoBar(a, b);
    }
    else if (framed && section == 0)
    {
        IndustrialHome(a, ImVec2(b.x, b.y - foot));
        infoBar(ImVec2(a.x, b.y - 84), b);
    }
    else if (section == 1)
    {
        // Upscaling: the catalogue of the families ILION has here, and the panel of the one picked
        const auto catalog = GatherUpscalers(feature);
        static const int order[] = { FamFsr4, FamHelix, FamDlss4, FamXess, FamFsr31, FamFsr2, FamFfx };

        if (upFamily < 0 || upFamily >= FamCount || !catalog.present[upFamily])
            upFamily = catalog.current >= 0 ? catalog.current : FamFsr4;

        const float third = (b.x - a.x - 32.f) / 3.f; // catalogue, version and monitor: three equal columns
        const float split = framed ? a.x + third : a.x + (b.x - a.x) * 0.36f;
        const ImVec2 la = a, lb(split, design != 0 ? b.y - foot : b.y);
        PanelRect(la, lb);
        Text(fUi, 20.f, ImVec2(la.x + 20, la.y + 18), pal::Text,
             design != 0 || framed ? Lx("Catalogue", "Catálogo", "Catálogo", "Каталог") : Lx("UPSCALER CATALOGUE", "CATÁLOGO DE ESCALADORES", "CATÁLOGO DE UPSCALERS", "КАТАЛОГ АПСКЕЙЛЕРОВ"));

        const char* filters[] = { Lx("All", "Todos", "Todos", "Все"), "AMD", "NVIDIA", "Intel",
                                  Lx("Community", "Comunidad", "Comunidade", "Сообщество") };
        At(lb.x - 20 - 170, la.y + 10);
        PushComboStyle();
        ImGui::SetNextItemWidth(U(170));
        IlionTheme::ShellComboLimit("##UpFilter");
        if (ImGui::BeginCombo("##UpFilter", filters[upFilter], ImGuiComboFlags_HeightLarge))
        {
            for (int i = 0; i < 5; i++)
                if (ImGui::Selectable(filters[i], i == upFilter))
                    upFilter = i;
            ImGui::EndCombo();
        }
        PopComboStyle();

        ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_ScrollbarBg, ImVec4(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_ScrollbarGrab, Tone(pal::Line));
        if (BeginArea("##UpList", ImVec2(la.x + 12, la.y + 66), ImVec2(lb.x - 12, lb.y - 12)))
        {
            for (const int family : order)
            {
                if (!catalog.present[family])
                    continue;
                const FamilyLook look = LookOf(family);
                if (upFilter > 0 && look.filter != upFilter)
                    continue;

                const ImVec2 p = Q(ImGui::GetCursorScreenPos());
                const float w = ImGui::GetContentRegionAvail().x / S - 6;
                ImGui::PushID(family);
                if (ImGui::InvisibleButton("row", Sz(w, 66)))
                    upFamily = family;
                const bool hov = ImGui::IsItemHovered();
                ImGui::PopID();

                const bool on = upFamily == family;
                ImDrawList* ldl = ImGui::GetWindowDrawList();
                const ImVec2 q(p.x + w, p.y + 66);
                ldl->AddRectFilled(P(p), P(q), Col(on ? Mix(pal::Panel, pal::Green, design != 0 ? 0.16f : 0.07f) : (hov ? pal::PanelHi : design != 0 ? pal::Field : pal::Panel)), design != 0 ? IlionTheme::shellRound : U(4.f));
                if (on)
                    for (int k = 3; k >= 1; k--)
                        ldl->AddRect(P(p.x - k + 1, p.y - k + 1), P(q.x + k - 1, q.y + k - 1), Col(pal::Green, 0.08f * (4 - k) * IlionTheme::shellGlow), U(5.f));
                if (design == 0 || on)
                    ldl->AddRect(P(p), P(q), Col(on ? pal::Green : pal::Line), design != 0 ? IlionTheme::shellRound : U(4.f), 0, on ? U(1.8f) : 1.f);
                Badge(ImVec2(p.x + 12, p.y + 9), 48.f, look.badge, look.tint);
                Text(fUi, 21.f, ImVec2(p.x + 76, p.y + 10), pal::Text, familyNames[family]);
                Text(fUi, 16.f, ImVec2(p.x + 76, p.y + 38), pal::Text2, look.subtitle);
                LedAt(ldl, ImVec2(q.x - 56, p.y + 33), 7.f, LedOfRank(FamilyRank(catalog, family)));
                Icon(9, ImVec2(q.x - 24, p.y + 33), 22.f, Col(pal::Text2));
                ImGui::Dummy(Sz(0, 4));
            }
        }
        ImGui::EndChild();
        ImGui::PopStyleColor(3);

        // Panel of the family picked: its state and its upscalers; the selection runs through ILION's own selector
        const ImVec2 pa(split + 16, a.y), pb = b;
        const UpscalerVariant* best = nullptr;
        const int rank = FamilyRank(catalog, upFamily, &best);
        const FamilyLook look = LookOf(upFamily);
        bool usable = false;
        std::string reason;
        for (const auto& v : catalog.variants)
        {
            if (v.family != upFamily)
                continue;
            usable = usable || v.usable;
            if (!v.usable && reason.empty())
                reason = v.reason;
        }

        const std::string heading = std::string(familyNames[upFamily]) + " - " + look.subtitle;
        const char* stateText = rank == 3   ? Lx("Loaded and active", "Cargado y activo", "Carregado e ativo", "Загружен и активен")
                                : rank == 2 ? Lx("Loaded", "Cargado", "Carregado", "Загружен")
                                : rank == 1 && RayUpscales() ? RayUpscalesText()
                                : rank == 1 ? Lx("Chosen, not running yet", "Elegido, aún sin ejecutarse", "Escolhido, ainda não em execução",
                                                 "Выбран, ещё не работает")
                                : usable    ? Lx("Available", "Disponible", "Disponível", "Доступен")
                                            : Lx("Not available here", "No disponible aquí", "Indisponível aqui", "Здесь недоступен");
        const char* fits = usable ? Lx("Compatible with this game and GPU", "Compatible con este juego y GPU", "Compatível com este jogo e GPU", "Совместим с этой игрой и GPU") : reason.c_str();
        const Led stateLed = usable || rank > 0 ? LedOfRank(rank) : Led::Red;
        const ImVec2 c(pa.x, pa.y + (framed ? 96.f + gapI : 118.f)), dFull(pb.x, pb.y - foot);
        const float mx = framed ? c.x + third + 8 : c.x + (dFull.x - c.x) * 0.57f;
        ImVec2 d(design != 0 ? dFull.x : mx - 8, dFull.y); // the new designs have no monitor here: its figures are in their panel
        int resolution = -1;
        if (framed)
        {
            // The upscaler picked: its badge, how it is and whether it fits; what just changed, at the right
            const ImVec2 end(pb.x, pa.y + 96.f);
            IlionTheme::Tiles::Frame(dl, P(pa), P(end), heading.c_str());
            const float middle = pa.y + 36.f + 30.f;
            Badge(ImVec2(pa.x + 15, middle - 21.f), 42.f, look.badge, look.tint);
            At(pa.x + 72, middle - 16.f);
            Pill(stateText, stateLed);
            const float after = pa.x + 72 + Measure(fUi, 18.f, stateText).x + 46.f + 18.f;
            const float size = IlionTheme::Tiles::FitSize(fUi, U(16.f), U(12.f), U(end.x - 330.f - after), fits) / U(1.f);
            Text(fUi, size, ImVec2(after, middle - size * 0.5f), usable ? pal::Text2 : pal::Red, fits);
            ApplyState(ImVec2(end.x - 310.f, middle - 9.f), 295.f);

            // Its settings: the ones that fit under the version, the rest over the page behind their bar
            const auto settings = [&]()
            {
                auto& page = IlionTheme::Tiles::page;
                page.alias["##UpscalerCombo"] = Lx("OptiScaler's list", "Lista de OptiScaler", "Lista do OptiScaler", "Список OptiScaler");
                if (!IsUpscalerActive(feature))
                    ModelBlock();
                shellHidesSelector = shellHidesUpscalerDiag = true;
                skipSectionTitle = "Upscalers";
                RenderUpscalerStateMessage(ctx);
                if (IsUpscalerActive(feature))
                    RenderActiveUpscalerSettings(ctx);
                skipSectionTitle = nullptr;
                shellHidesSelector = shellHidesUpscalerDiag = false;
                RescanRow();
                if (FfxApiProxy::SrSwitchLocked())
                    IlionTheme::Tiles::Note(pal::Yellow, Tr("It can't be changed while a benchmark is running."));
            };
            static int all = 4;
            const float chosen = c.y + 84.f;
            const int room = (std::max)(4, (int) ((dFull.y - barH - gapI - chosen - gapI - IlionTheme::Tiles::frameHead) / 36.f));
            const bool more = all > room + 1;
            std::vector<const char*> bars { Lx("Resolution and output scaling", "Resolución y escalado de salida", "Resolução e escala de saída", "Разрешение и масштаб вывода") };
            if (more)
                bars.push_back(Lx("More settings of the upscaler", "Más ajustes del escalador", "Mais ajustes do upscaler", "Другие настройки апскейлера"));
            resolution = Bars(pa, dFull, "upscaling", bars);
            d.y -= barH + gapI;
            const char* title = Lx("Upscaler settings", "Ajustes del escalador", "Ajustes do upscaler", "Настройки апскейлера");
            if (resolution == 0)
                ResolutionPage(c, ImVec2(dFull.x, d.y));
            else if (resolution == 1 && more)
                SheetPage("##iUpMore", c, ImVec2(dFull.x, d.y), bars[1], "-", [&]() { IlionTheme::Tiles::page.from = room; settings(); all = IlionTheme::Tiles::page.asked; }, 2);
            else
            {
                TilePage("##iUpVersion", c, ImVec2(d.x, chosen), [&]() { VariantBlock(catalog); }, 1);
                DrawD4rWarning();
                SheetPage("##iUpRows", ImVec2(c.x, chosen + gapI), d, title, "-",
                          [&]()
                          {
                              IlionTheme::Tiles::page.limit = more ? room : 0;
                              settings();
                              all = IlionTheme::Tiles::page.asked;
                          },
                          1);
            }
        }
        else
        {
        PanelRect(pa, ImVec2(pb.x, pa.y + 104));
        Badge(ImVec2(pa.x + 16, pa.y + 14), 76.f, look.badge, look.tint);
        dl->PushClipRect(P(pa.x, pa.y), P(pb.x - 190, pa.y + 104), true);
        Text(fUi, 32.f, ImVec2(pa.x + 112, pa.y + 14), pal::Text,
             (std::string(familyNames[upFamily]) + " - " + look.subtitle).c_str());
        dl->PopClipRect();

        At(pa.x + 112, pa.y + 58);
        Pill(stateText, usable || rank > 0 ? LedOfRank(rank) : Led::Red);
        ImGui::SameLine(0, U(18));
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + U(6));
        const float pillEnd = Q(ImGui::GetCursorScreenPos()).x;
        dl->PushClipRect(P(pillEnd, pa.y + 50), P(pb.x - 190, pa.y + 104), true);
        Label(usable ? Lx("Compatible with this game and GPU", "Compatible con este juego y GPU", "Compatível com este jogo e GPU",
                          "Совместим с этой игрой и GPU")
                     : reason.c_str(),
              usable ? pal::Text2 : pal::Red, 16.f);
        dl->PopClipRect();
            PanelRect(c, d);
        }

        // Upscaling monitor: what runs, from the running feature and the dispatch diagnostics
        if (design == 0 && resolution < 0)
        {
            const ImVec2 m0(mx + 8, c.y), m1(dFull.x, d.y);
            PanelRect(m0, m1, false, &pal::Green);
            dl->PushClipRect(P(m0.x + 2, m0.y + 2), P(m1.x - 2, m1.y - 2), true);
            Text(fUi, 15.f, ImVec2(m0.x + 18, m0.y + 14), pal::Text2,
                 Lx("UPSCALING MONITOR", "MONITOR DE ESCALADO", "MONITOR DE ESCALA", "МОНИТОР МАСШТАБИРОВАНИЯ"));
            // OpenRR upscales without an upscaler of OptiScaler: its own figures
            const bool byOpenRr = !upscalerOn && RayUpscales();
            const auto openRrNow = byOpenRr ? IlionOpenRr::Get().telemetry : IlionOpenRr::Telemetry {};
            LedAt(dl, ImVec2(m1.x - 40, m0.y + 30), 6.f, upscalerOn || byOpenRr ? Led::Green : upscalerIdle ? Led::Yellow : Led::Off);

            // The technology in the radioactive yellow of ILION
            const std::string tech = byOpenRr ? std::string("Ray Reconstruction \xC2\xB7 OpenRR")
                                     : upscalerOn || upscalerIdle ? UpscalerLabel(feature) : std::string(Tr("None"));
            // "FSR 4.1.2" in yellow, what follows it ("· Driver (via SDK)") in white
            {
                const size_t cut = tech.find(" \xC2\xB7");
                const size_t paren = tech.find(" (");
                const size_t split = cut != std::string::npos ? cut : paren;
                const bool known = upscalerOn || upscalerIdle || byOpenRr;
                const std::string first = split != std::string::npos ? tech.substr(0, split) : tech;
                // A long name (D4R's Ray Reconstruction) is drawn smaller, never cut
                const float size = 28.f * (std::min)(1.f, (m1.x - m0.x - 36) / (std::max)(1.f, Measure(fUi, 28.f, tech.c_str()).x));
                const float y = m0.y + 38 + (28.f - size) * 0.6f;
                Text(fUi, size, ImVec2(m0.x + 18, y), known ? pal::Yellow : pal::Text2, first.c_str());
                if (split != std::string::npos)
                    Text(fUi, size, ImVec2(m0.x + 18 + Measure(fUi, size, first.c_str()).x, y), pal::Text, tech.substr(split).c_str());
            }

            std::string impl = "-";
            if (upscalerOn && RunsSwitchedFfx(feature->GetUpscalerType()))
                impl = Tr(FfxApiProxy::SrDiagGetSnapshot().activeName.c_str());
            else if (upscalerOn && D4rFeature(feature))
                impl = "D4R";
            else if (byOpenRr)
                impl = openRrNow.build.empty() ? std::string("OpenRR") : "OpenRR " + openRrNow.build;
            else if (best != nullptr && rank == 3)
                impl = best->name;
            Text(fUi, 16.f, ImVec2(m0.x + 18, m0.y + 76), pal::Text2,
                 (std::string(Lx("Implementation", "Implementación", "Implementação", "Реализация")) + ":  " + impl).c_str());

            const char* runState = upscalerOn || byOpenRr ? Lx("Running", "En ejecución", "Em execução", "Работает")
                                   : upscalerIdle ? Tr("Idle")
                                                  : Lx("Not running", "Sin ejecutar", "Sem executar", "Не работает");
            At(m0.x + 18, m0.y + 102);
            Pill(runState, upscalerOn || byOpenRr ? Led::Green : upscalerIdle ? Led::Yellow : Led::Off);

            // The file that runs: its version and its path, as the loader reports them
            std::wstring dllPath;
            std::string fileVersion;
            if (upscalerOn && RunsSwitchedFfx(feature->GetUpscalerType()))
                dllPath = FfxApiProxy::Dx12Module_SR_Path();
            if (best != nullptr && rank == 3 && best->entry != nullptr)
            {
                if (dllPath.empty())
                    dllPath = best->entry->path;
                fileVersion = best->entry->fileVersion;
            }
            // The version at the right of the state when both fit with 14 of room between them, else on its own line
            float ys = 0.f;
            if (!fileVersion.empty())
            {
                const std::string version = std::string(Tr("File version")) + ": " + fileVersion;
                const float versionW = Measure(fUi, 15.f, version.c_str()).x;
                const float stateEnd = m0.x + 18 + Measure(fUi, 18.f, runState).x + 46;
                if (stateEnd + 14 + versionW <= m1.x - 18)
                    Text(fUi, 15.f, ImVec2(m1.x - 18 - versionW, m0.y + 109), pal::Text2, version.c_str());
                else
                {
                    Text(fUi, 15.f, ImVec2(m0.x + 18, m0.y + 140), pal::Text2, version.c_str());
                    ys = 24.f;
                }
            }

            // Resolution: what the game renders in white, what reaches the screen in yellow
            const unsigned renderW = upscalerOn ? feature->RenderWidth() : openRrNow.renderW;
            if (renderW > 0)
            {
                const unsigned targetW = upscalerOn ? feature->TargetWidth() : openRrNow.outputW;
                const std::string in = StrFmt("%ux%u", renderW, upscalerOn ? feature->RenderHeight() : openRrNow.renderH);
                const std::string out = StrFmt("%ux%u", targetW, upscalerOn ? feature->TargetHeight() : openRrNow.outputH);
                float x = m0.x + 18;
                Text(fUi, 22.f, ImVec2(x, m0.y + 146 + ys), pal::Text, in.c_str());
                x += Measure(fUi, 22.f, in.c_str()).x;
                Text(fUi, 22.f, ImVec2(x, m0.y + 146 + ys), pal::Text2, "  ->  ");
                x += Measure(fUi, 22.f, "  ->  ").x;
                Text(fUi, 22.f, ImVec2(x, m0.y + 146 + ys), pal::Yellow, out.c_str());
                const float factor = (float) targetW / renderW;
                Text(fUi, 15.f, ImVec2(m0.x + 18, m0.y + 176 + ys), pal::Text2,
                     StrFmt("%s %.2fx  ·  %s %.0f%%", Lx("Factor", "Factor", "Fator", "Коэффициент"), factor,
                            Lx("rendered pixels", "píxeles renderizados", "pixels renderizados", "отрисовано пикселей"), 100.0f / (factor * factor))
                         .c_str());
            }

            // Upscaler GPU time: its average and a short graph of the last frames, as measured by OptiScaler
            const auto& times = state.upscaleTimes;
            const size_t count = (std::min)(times.size(), (size_t) 120);
            double sum = 0.0, top = 1.0;
            int valid = 0;
            for (size_t k = times.size() - count; k < times.size(); k++)
            {
                if (times[k] > 0.0)
                {
                    sum += times[k];
                    valid++;
                    top = (std::max)(top, times[k]);
                }
            }

            float y = m0.y + 204 + ys;
            if (byOpenRr && openRrNow.haveStats)
            {
                Text(fUi, 15.f, ImVec2(m0.x + 18, y), pal::Text2, Lx("Upscaler time", "Tiempo del escalador", "Tempo do upscaler", "Время апскейлера"));
                const std::string last = StrFmt("%.2f ms", openRrNow.rawLast);
                Text(fUi, 18.f, ImVec2(m1.x - 18 - Measure(fUi, 18.f, last.c_str()).x, y - 2), pal::Green, last.c_str());
                y += 28;
            }
            else if (upscalerOn && valid > 0 && state.UpscalerTimed())
            {
                Text(fUi, 15.f, ImVec2(m0.x + 18, y), pal::Text2, Lx("Upscaler time", "Tiempo del escalador", "Tempo do upscaler", "Время апскейлера"));
                const std::string avg = StrFmt("%.2f ms", sum / valid);
                Text(fUi, 18.f, ImVec2(m1.x - 18 - Measure(fUi, 18.f, avg.c_str()).x, y - 2), pal::Green, avg.c_str());
                const ImVec2 ga(m0.x + 18, y + 24), gb(m1.x - 18, y + 60);
                dl->AddRect(P(ga), P(gb), Col(pal::Line));
                if (count > 1)
                {
                    ImVec2 pts[120];
                    for (size_t k = 0; k < count; k++)
                    {
                        const double v = std::clamp(times[times.size() - count + k], 0.0, top);
                        pts[k] = P(ga.x + (gb.x - ga.x) * k / (float) (count - 1), gb.y - (gb.y - ga.y) * (float) (v / top));
                    }
                    dl->AddPolyline(pts, (int) count, Col(pal::Orange), 0, U(1.3f));
                }
                y = gb.y + 8;

                // Its share of the frame time (two measured times, not a loss of FPS) and the shaders OptiScaler times
                const double frame = ctx.frameTime;
                if (std::isfinite(frame) && frame > 0.0)
                {
                    Text(fUi, 14.f, ImVec2(m0.x + 18, y), pal::Text2,
                         StrFmt("%s %.0f%%", Lx("Upscaler time / frame time:", "Tiempo del escalador / frametime:", "Tempo do upscaler / frametime:",
                                                "Время апскейлера / время кадра:"),
                                std::clamp(sum / valid / frame * 100.0, 0.0, 100.0))
                             .c_str());
                    y += 20;
                }
                int shaders = 0;
                double shaderMs = 0.0;
                for (const auto& [name, time, included, instance] : state.detailedGpuTimes)
                {
                    if (included)
                    {
                        shaders++;
                        shaderMs += time;
                    }
                }
                if (shaders > 0)
                {
                    Text(fUi, 14.f, ImVec2(m0.x + 18, y), pal::Text2,
                         StrFmt("%s: %d  ·  %.2f ms", Lx("Shaders timed on the GPU", "Shaders medidos en GPU", "Shaders medidos na GPU", "Шейдеров измерено на GPU"),
                                shaders, shaderMs)
                             .c_str());
                    y += 20;
                }
            }

            // The path of the dll that runs: small, on up to two lines, whole in its tooltip
            if (!dllPath.empty())
            {
                y += 6;
                const std::string path = wstring_to_string(dllPath);
                Text(fUi, 13.f, ImVec2(m0.x + 18, y), pal::Dim, "DLL");
                const ImVec2 t0 = P(m0.x + 18, y + 16), t1 = P(m1.x - 18, m1.y - 34);
                const float lineHeight = U(15.f);
                const float room = t1.x - t0.x;
                float ly = t0.y;
                size_t from = 0;
                bool cut = false;
                while (from < path.size())
                {
                    if (ly + lineHeight > t1.y)
                    {
                        cut = true;
                        break;
                    }
                    size_t to = from + 1;
                    while (to < path.size() && fUi->CalcTextSizeA(U(13.f), FLT_MAX, 0.0f, path.c_str() + from, path.c_str() + to + 1).x <= room)
                        to++;
                    dl->AddText(fUi, U(13.f), ImVec2(t0.x, ly), Col(pal::Text2), path.c_str() + from, path.c_str() + to);
                    from = to;
                    ly += lineHeight;
                }
                if (cut && ImGui::IsWindowHovered() && ImGui::IsMouseHoveringRect(t0, t1))
                    ImGui::SetTooltip("%s", path.c_str());
            }

            // Who wants another upscaler looks here
            if (RayUpscales())
                dl->AddText(fUi, U(17.f), P(ImVec2(m0.x + 18, m1.y - 78)), Col(pal::Yellow), RaySignText(), nullptr, U(m1.x - m0.x - 36));

            // What the game feeds the upscaler, and its API
            Text(fUi, 15.f, ImVec2(m0.x + 18, m1.y - 28), pal::Dim,
                 StrFmt("%s: %s  ·  %s", Lx("Input", "Entrada", "Entrada", "Вход"), ApiUpscalerInputName(state.currentInputApiName).c_str(),
                        ApiName(state.api))
                     .c_str());
            dl->PopClipRect();
        }

        if (!framed)
        {
        // Version / implementation: the upscalers of the family, with their state, chosen as the classic selector does
        At(c.x + 18, c.y + 18);
        Label(Lx("Version / Implementation", "Versión / Implementación", "Versão / Implementação", "Версия / реализация"), pal::Text, 18.f);

        const bool locked = FfxApiProxy::SrSwitchLocked();
        std::string preview = "-";
        int previewRank = -1;
        for (const auto& v : catalog.variants)
        {
            if (v.family != upFamily)
                continue;
            const int value = v.status.active ? 3 : v.status.loaded ? 2 : v.status.selected ? 1 : 0;
            if (value > previewRank)
            {
                previewRank = value;
                preview = value > 0 ? (v.shortName.empty() ? v.name : v.shortName) : std::string(Lx("Choose one", "Elige uno", "Escolha um", "Выберите"));
            }
        }

        const float rescanW = 150;
        At(c.x + 18, c.y + 46);
        ImGui::BeginDisabled(locked);
        PushComboStyle();
        ImGui::SetNextItemWidth(U(d.x - c.x - 36 - rescanW - 12));
        IlionTheme::ShellComboLimit("##UpVariant");
        if (ImGui::BeginCombo("##UpVariant", preview.c_str(), ImGuiComboFlags_HeightLarge))
        {
            UpscalerVariantItems(catalog, upFamily, true, fUi);
            ImGui::EndCombo();
        }
        PopComboStyle();
        ImGui::EndDisabled();
        DrawD4rWarning();

        At(d.x - 18 - rescanW, c.y + 46);
        if (Button("##UpRescan", Lx("Rescan", "Buscar otra vez", "Buscar de novo", "Искать снова"), ImVec2(rescanW, 46)))
            RescanSrVariants();

        float y = c.y + 104;
        if (locked)
        {
            At(c.x + 18, y);
            Label(Tr("It can't be changed while a benchmark is running."), pal::Yellow, 16.f);
            y += 26;
        }

        // Its own options (those of the Upscaling tab) and the diagnostics, in an area that scrolls
        ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_ScrollbarBg, ImVec4(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_ScrollbarGrab, Tone(pal::Line));
        if (BeginArea("##UpFolds", ImVec2(c.x + 18, y), ImVec2(d.x - 6, d.y - 56)))
        {
            const float fw = ImGui::GetContentRegionAvail().x / S - 12;

            // The settings of the upscaler that runs (model, presets, options of each technology); the selector is the
            // one above, the name of the card is the panel's own
            PushContentStyle();
            ImGui::PushFont(fUi, U(Fs(17.f)));
            shellHidesSelector = true;
            skipSectionTitle = "Upscalers";
            shellHidesUpscalerDiag = true;
            RenderUpscalerStateMessage(ctx);
            if (IsUpscalerActive(feature))
                RenderActiveUpscalerSettings(ctx);
            skipSectionTitle = nullptr;
            shellHidesSelector = false;
            shellHidesUpscalerDiag = false;
            ImGui::PopFont();
            PopContentStyle();

            ImGui::Dummy(Sz(0, 8));

            if (IsUpscalerActive(feature) &&
                Fold("##UpAdv", Lx("Advanced options", "Opciones avanzadas", "Opções avançadas", "Расширенные параметры"), &upAdvanced, 10, fw))
            {
                PushContentStyle();
                ImGui::PushFont(fUi, U(Fs(17.f)));
                ImGui::Indent(U(10));
                RenderUpscaleRatioSettings(ctx);
                ImGui::Spacing();
                RenderOutputScalingSettings(ctx);
                ImGui::Unindent(U(10));
                ImGui::PopFont();
                PopContentStyle();
            }

        }
        ImGui::EndChild();
        ImGui::PopStyleColor(3);

        ApplyState(ImVec2(c.x + 18, d.y - 46));
        }
        infoBar(ImVec2(design != 0 ? a.x : pa.x, pb.y - 84), pb);
    }
    else
    {
        // The other modules: their sub-sections as the secondary navigation, each tab drawn by its own code in the
        // layout of the new interface
        int shown[8];
        int shownCount = 0;
        for (int k = 0; k < subCount && shownCount < 8; k++)
        {
            if (subs[k].layout == &lReadings || (design == 0 && subs[k].layout == &lMeters)) // Readings: now in the Overlay page
                continue;
            // The simple pages of the new designs: these four only repeat controls or give details, they are behind Advanced
            if (design != 0 && !designAdvanced[section] &&
                (strcmp(subs[k].tab, "Anti-Ghosting") == 0 || strcmp(subs[k].tab, "Custom") == 0 || subs[k].layout == &lMeters || k == subReShade))
                continue;
            if (olive && strcmp(subs[k].tab, "Custom") == 0)
                continue; // ILION dev.71: Clean Olive has no pinned cards page
            if (subs[k].section == section && tabVisible(tabIndex(subs[k].tab)))
                shown[shownCount++] = k;
        }

        if (shownCount > 0)
        {
            if (std::none_of(shown, shown + shownCount, [&](int k) { return k == subTab[section]; }))
                subTab[section] = shown[0];

            const Sub& sub = subs[subTab[section]];

            // The ReShade panel belongs to its sub-section: leaving it closes the panel
            if (subTab[section] != subReShade && !(design != 0 && subTab[section] == subCompare))
            {
                reshadePanelOpen = false;
                reshadePanelAmount = 0.0f;
            }

            // ILION 1.5.0: the sub-sections as one centred row of equal tabs, as wide as the longest name; the
            // natural widths from the left edge only when equal tabs don't fit
            float x = a.x;
            float tabW = 0.0f;
            const bool simple = design != 0 && HasSimplePage(sub);
            const bool tabs = shownCount > 1 || (simple && designExpert);
            if (design != 0)
            {
                if (tabs)
                    DesignTabs(shown, shownCount, a, simple && designExpert);
            }
            else if (shownCount > 1)
            {
                for (int n = 0; n < shownCount; n++)
                    tabW = (std::max)(tabW, Measure(fUi, 18.f, subs[shown[n]].name[li]).x + 40);
                const float rowW = tabW * shownCount + 8.0f * (shownCount - 1);
                if (rowW <= b.x - a.x)
                    x = a.x + ((b.x - a.x) - rowW) * 0.5f;
                else
                    tabW = 0.0f;
                for (int n = 0; n < shownCount; n++)
                {
                    const int k = shown[n];
                    const char* label = subs[k].name[li];
                    const float w = tabW > 0.0f ? tabW : Measure(fUi, 18.f, label).x + 40;
                    At(x, a.y);
                    ImGui::PushID(k);
                    if (Button("##sub", label, ImVec2(w, 44), subTab[section] == k, pal::Yellow, 18.f))
                        subTab[section] = k;
                    ImGui::PopID();
                    x += w + 8;
                }
            }

            float top = tabs ? a.y + 60 : a.y;

            // The pinned cards: say what they are (the same controls as in their modules, gathered on one page)
            if (strcmp(sub.tab, "Custom") == 0 && !framed)
            {
                At(a.x + 4, top);
                Label(Lx("Cards you pin from the other modules, gathered on one page. They are the same controls, not copies: a change "
                         "here is the change there. Choose which ones with Customise.",
                         "Tarjetas que fijas desde los demás módulos, reunidas en una sola página. Son los mismos controles, no copias: "
                         "un cambio aquí es el cambio allí. Elige cuáles con Personalizar.",
                         "Cartões que você fixa a partir dos outros módulos, reunidos numa página. São os mesmos controles, não cópias: "
                         "uma mudança aqui é a mudança lá. Escolha quais em Personalizar.",
                         "Карточки, закреплённые из других модулей, на одной странице. Это те же элементы управления, а не копии: "
                         "изменение здесь — то же изменение там. Выберите их через «Настроить»."),
                      pal::Text2, 15.f);
                top += 30;
            }
            shellFgInstrumentsApart = sub.layout == &lFrameGen;
            shellFgQuickInline = sub.layout == &lFrameGen;
            const ImVec2 from(a.x, top), to(b.x, b.y - foot);
            if (framed ? !IndustrialPage(sub, from, to) : design == 0 || (simple && designAdvanced[section]) || !SimplePage(sub, from, to))
                tabPanel(tabIndex(sub.tab), ImVec2(a.x, top), ImVec2(b.x, b.y - foot), "##ShellTab", sub.layout, sub.flow);
            shellFgInstrumentsApart = false;
            shellFgQuickInline = false;
        }
        else
        {
            const ImVec2 d(b.x, b.y - foot);
            PanelRect(a, d);
            At(a.x + 18, a.y + 18);
            Label(Lx("Nothing to show in this section for this game.", "Nada que mostrar en esta sección para este juego.",
                     "Nada a mostrar nesta seção para este jogo.", "В этом разделе для этой игры ничего нет."),
                  pal::Text2, 18.f);
        }

        infoBar(ImVec2(a.x, b.y - 84), b);
    }

    ImGui::End();
    ImGui::PopStyleColor(2);
}

#pragma execution_character_set(pop)
