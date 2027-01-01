#pragma once

#include <imgui/imgui.h>
#include <imgui/imgui_internal.h>

#include <cstring>
#include <initializer_list>
#include <algorithm>
#include <string>
#include <map>
#include <vector>

// Industrial look of ILION: the palette, the style built from it and the two controls that are drawn by hand.
// Only what things look like lives here. The controls take and return exactly what the ImGui ones they stand in
// for do, with the same ids, so whatever is wired to them doesn't know the difference.
namespace IlionTheme
{
// Set by MenuCommon::ApplyThemeStyle from the config. Off is the classic theme with its own color settings.
inline bool industrial = true;

// How the parts of the ILION themes are drawn. Same controls, same layout; only the drawing changes.
enum class Skin
{
    Industrial, // ILION: 70s Soviet instrument panel, aged metal, keys with relief, pilot lamps
    Terminal,   // Fallout: retro-futuristic terminal, phosphor text, amber keys and indicators, scanlines
    Flat,       // Light: bright, flat keys, thin lines, few frames
    Crt,        // Fallout 2: the terminal drawn on an old curved CRT, aged phosphor, glow and wear
};

inline Skin skin = Skin::Industrial;

// Fallout and Fallout 2 share the terminal way of drawing; Fallout 2 adds the glass of the screen
inline bool TerminalLike() { return skin == Skin::Terminal || skin == Skin::Crt; }

// Fonts of the themes. Fallout and Light take fonts Windows already has; Fallout 2 carries two OFL fonts in the
// dll (Share Tech Mono for text, Russo One for names), Consolas merged in for the signs they lack. Null: the menu's.
inline ImFont* terminalFont = nullptr;
inline ImFont* modernFont = nullptr;
inline ImFont* segoeFont = nullptr;     // ILION designs: the blue design's text and figures
inline ImFont* segoeBoldFont = nullptr;
inline ImFont* crtFont = nullptr;
inline ImFont* crtTitleFont = nullptr;

inline ImFont* SkinFont()
{
    if (!industrial)
        return nullptr;

    return skin == Skin::Terminal ? terminalFont : skin == Skin::Crt ? crtFont : skin == Skin::Flat ? modernFont : nullptr;
}

// ILION: the FSR 4 model only, an intense radioactive amber (#FFB000) used nowhere else: not ILION's yellow, not the
// oranges of FPS and input, not red; on light backgrounds only darker, still clearly amber
inline ImVec4 Fsr4ModelAmber(const ImVec4& background)
{
    const float light = background.x * 0.299f + background.y * 0.587f + background.z * 0.114f;
    return light > 0.55f ? ImVec4(0.72f, 0.46f, 0.00f, 1.0f) : ImVec4(1.00f, 0.69f, 0.00f, 1.0f);
}

// ILION in the window name: a radioactive yellow, darker on light backgrounds so it can still be read
inline ImVec4 IlionYellow(const ImVec4& background)
{
    const float light = background.x * 0.299f + background.y * 0.587f + background.z * 0.114f;
    return light > 0.55f ? ImVec4(0.62f, 0.46f, 0.00f, 1.0f) : ImVec4(1.00f, 0.86f, 0.08f, 1.0f);
}

// The window name drawn in three pieces: what comes before ILION, ILION in its yellow, the rest
inline void AddWindowName(ImDrawList* draw, ImFont* font, float size, const ImVec2& pos, ImU32 colour, ImU32 ilionColour,
                          const char* name, const char* end = nullptr)
{
    if (end == nullptr)
        end = name + strlen(name);

    const char* at = nullptr;
    for (const char* p = name; p + 5 <= end; p++)
    {
        if (strncmp(p, "ILION", 5) == 0)
        {
            at = p;
            break;
        }
    }

    if (at == nullptr)
    {
        draw->AddText(font, size, pos, colour, name, end);
        return;
    }

    float x = pos.x;
    draw->AddText(font, size, ImVec2(x, pos.y), colour, name, at);
    x += font->CalcTextSizeA(size, FLT_MAX, 0.0f, name, at).x;
    draw->AddText(font, size, ImVec2(x, pos.y), ilionColour, at, at + 5);
    x += font->CalcTextSizeA(size, FLT_MAX, 0.0f, at, at + 5).x;
    draw->AddText(font, size, ImVec2(x, pos.y), colour, at + 5, end);
}

// Font of names (plates, card heads, tabs, the title bar). Only Fallout 2 has one; null keeps the current font.
inline ImFont* TitleFont() { return industrial && skin == Skin::Crt ? crtTitleFont : nullptr; }

// Text drawn with the title font when there is one, at the size in use
inline void AddTitleText(ImDrawList* draw, const ImVec2& pos, ImU32 colour, const char* text, const char* end = nullptr)
{
    if (ImFont* font = TitleFont())
        draw->AddText(font, ImGui::GetFontSize(), pos, colour, text, end);
    else
        draw->AddText(pos, colour, text, end);
}

inline ImVec2 TitleTextSize(const char* text, const char* end = nullptr)
{
    if (ImFont* font = TitleFont())
        return font->CalcTextSizeA(ImGui::GetFontSize(), FLT_MAX, 0.0f, text, end);

    return ImGui::CalcTextSize(text, end);
}

// Colours of states written in the menu (fine, warning, error). The ILION and classic themes keep the exact colour
// written where it is used; the other two get one they can be read on.
enum class Role
{
    Good,
    Warn,
    Bad,
    Active, // the name of a technology that is running (upscaler in use, FG and its multiplier)
};

inline bool shell = false;
inline std::string drawnPage; // the page of the menu that is open, for the log
inline bool shellLight = false; // the ground is light: the colours of the figures go dark

inline ImVec4 Themed(const ImVec4& original, Role role)
{
    if (shell && shellLight) // the white style: the same meanings, dark enough to be read on it
        return role == Role::Good   ? ImVec4(0.118f, 0.478f, 0.118f, 1.0f)
               : role == Role::Warn ? ImVec4(0.525f, 0.369f, 0.000f, 1.0f)
               : role == Role::Bad  ? ImVec4(0.702f, 0.125f, 0.102f, 1.0f)
                                    : ImVec4(0.659f, 0.263f, 0.000f, 1.0f);
    if (!industrial || skin == Skin::Industrial)
        return original;

    // Running technologies: radioactive orange in Light and Fallout, the colour of "good" in the other terminal
    if (role == Role::Active)
    {
        if (skin == Skin::Flat)
            return ImVec4(0.82f, 0.34f, 0.00f, 1.0f);
        if (skin != Skin::Crt)
            role = Role::Good;
        else
            return ImVec4(1.00f, 0.62f, 0.18f, 1.0f);
    }

    // Fallout 2: aged phosphor and amber, softer than the other terminal
    // Active, running: a bright retro orange (FG multipliers, the upscaler in use); warnings in aged yellow
    if (skin == Skin::Crt)
        return role == Role::Good ? ImVec4(1.00f, 0.62f, 0.18f, 1.0f)
               : role == Role::Warn ? ImVec4(0.90f, 0.80f, 0.34f, 1.0f)
                                    : ImVec4(0.95f, 0.30f, 0.24f, 1.0f);

    if (TerminalLike())
        return role == Role::Good ? ImVec4(0.30f, 1.00f, 0.50f, 1.0f)
               : role == Role::Warn ? ImVec4(1.00f, 0.72f, 0.15f, 1.0f)
                                    : ImVec4(1.00f, 0.32f, 0.22f, 1.0f);

    // Light: a livelier phosphor green, still dark enough to read on the grey
    return role == Role::Good ? ImVec4(0.02f, 0.56f, 0.18f, 1.0f)
           : role == Role::Warn ? ImVec4(0.70f, 0.40f, 0.00f, 1.0f)
                                : ImVec4(0.76f, 0.12f, 0.10f, 1.0f);
}

// Painted steel
inline ImVec4 GraphiteDeep { 0.070f, 0.075f, 0.070f, 1.0f };
inline ImVec4 Graphite { 0.105f, 0.110f, 0.103f, 1.0f };
inline ImVec4 Panel { 0.140f, 0.150f, 0.135f, 1.0f };
inline ImVec4 OliveDim { 0.185f, 0.205f, 0.150f, 1.0f };
inline ImVec4 Olive { 0.255f, 0.285f, 0.195f, 1.0f };
inline ImVec4 OliveLit { 0.340f, 0.380f, 0.250f, 1.0f };
inline ImVec4 OlivePressed { 0.150f, 0.170f, 0.120f, 1.0f };

// Bare metal of edges and levers
inline ImVec4 MetalDark { 0.270f, 0.285f, 0.260f, 1.0f };
inline ImVec4 Metal { 0.430f, 0.450f, 0.410f, 1.0f };
inline ImVec4 MetalLight { 0.640f, 0.660f, 0.610f, 1.0f };
inline ImVec4 Shadow { 0.020f, 0.022f, 0.020f, 1.0f };

// Engraved text
inline ImVec4 Text { 0.870f, 0.885f, 0.810f, 1.0f };
inline ImVec4 TextDim { 0.560f, 0.590f, 0.490f, 1.0f };
inline ImVec4 TextTitle { 0.760f, 0.800f, 0.620f, 1.0f };

// Lamps
inline ImVec4 LampGreen { 0.224f, 1.000f, 0.078f, 1.0f }; // #39FF14
inline ImVec4 LampGreenDim { 0.150f, 0.520f, 0.090f, 1.0f };
inline ImVec4 LampAmber { 1.000f, 0.690f, 0.000f, 1.0f };
// ILION dev.51-exp4: radioactive orange, the accent of NVIDIA FG Lite's name in the frame generation selector
inline ImVec4 RadioactiveOrange { 1.000f, 0.480f, 0.020f, 1.0f };
// The amber of the comparison's screen: ORBITA's name, wherever it is shown
inline ImVec4 RadioactiveAmber { 1.000f, 0.720f, 0.100f, 1.0f };

// Text with its first `accent` part in another colour, drawn at pos (the whole text in `colour` when it has no such part)
inline void AddTextAccent(ImDrawList* draw, ImVec2 pos, ImU32 colour, const char* text, const char* accent, ImU32 accentColour)
{
    const char* at = accent != nullptr && *accent != 0 ? std::strstr(text, accent) : nullptr;
    if (at == nullptr)
    {
        draw->AddText(pos, colour, text);
        return;
    }

    const char* end = at + std::strlen(accent);
    draw->AddText(pos, colour, text, at);
    pos.x += ImGui::CalcTextSize(text, at).x;
    draw->AddText(pos, accentColour, at, end);
    pos.x += ImGui::CalcTextSize(at, end).x;
    draw->AddText(pos, colour, end);
}
inline ImVec4 LampRed { 0.800f, 0.000f, 0.000f, 1.0f }; // #CC0000
inline ImVec4 RedDim { 0.400f, 0.060f, 0.050f, 1.0f };
inline ImVec4 RedLit { 0.580f, 0.080f, 0.060f, 1.0f };

inline ImVec4 Alpha(const ImVec4& color, float alpha) { return ImVec4(color.x, color.y, color.z, alpha); }

inline ImVec4 Shade(const ImVec4& color, float factor)
{
    return ImVec4(ImMin(color.x * factor, 1.0f), ImMin(color.y * factor, 1.0f), ImMin(color.z * factor, 1.0f), color.w);
}

// ILION dev.58: the controls of the menu drawn with the components of the new interface (menu/ilion_shell.inl), set
// only while it draws. Each control keeps its own behaviour, only its look changes.

// ILION designs: 0 the interface as published, 1 green (tiles), 2 blue (settings). Flat parts without halos nor
// relief; only the drawing changes. shellRound is the radius of its controls and shellCardRound of its cards, in pixels
inline int shellDesign = 0;
inline float shellRound = 8.0f, shellCardRound = 12.0f;
inline bool Design() { return shell && shellDesign != 0; }
inline float letter = 1.0f; // how much bigger the small letters are: only Clean Olive in full has them bigger
inline bool White() { return shell && shellDesign == 3; } // white and orange: square, light, with thin lines
inline ImVec4 OnAccent { 0.05f, 0.08f, 0.09f, 1.f }; // text over a part filled with the accent

// Width all the keys of a row take in the new designs: the one of the longest name
inline float rowKeyWidth = 0.0f;
inline float rowKeyExact = 0.0f; // a width shared out among the keys of a row, which then fill it
struct EqualKeys
{
    float before = rowKeyWidth;
    EqualKeys(const char* const* names, int count)
    {
        rowKeyWidth = 0.0f;
        for (int i = 0; i < count; i++)
            rowKeyWidth = ImMax(rowKeyWidth, ImGui::CalcTextSize(names[i], nullptr, true).x + ImGui::GetStyle().FramePadding.x * 2.0f);
    }
    ~EqualKeys() { rowKeyWidth = before; }
};

// Keys of one size: the width of a key goes up in even steps, so the keys of a row come out equal
inline float KeyWidth(float natural)
{
    if (!Design())
        return natural;
    if (rowKeyExact > 0.0f)
        return rowKeyExact;
    const float step = ImFloor(ImGui::GetFontSize() * 3.0f);
    return ImMax(step * 2.0f, ImCeil(ImMax(natural, rowKeyWidth) / step) * step);
}

namespace ShellPal
{
inline ImVec4 Bg { 0.035f, 0.041f, 0.038f, 1.f };
inline ImVec4 Panel { 0.058f, 0.068f, 0.062f, 1.f };
inline ImVec4 PanelHi { 0.078f, 0.092f, 0.083f, 1.f };
inline ImVec4 Field { 0.070f, 0.082f, 0.075f, 1.f };
inline ImVec4 Line { 0.15f, 0.19f, 0.16f, 1.f };
inline ImVec4 Text { 0.93f, 0.95f, 0.92f, 1.f };
inline ImVec4 Text2 { 0.62f, 0.67f, 0.62f, 1.f };
inline ImVec4 Dim { 0.38f, 0.42f, 0.39f, 1.f };
inline ImVec4 Green { 0.69f, 1.00f, 0.10f, 1.f };
inline ImVec4 Orange { 1.00f, 0.48f, 0.10f, 1.f };
inline ImVec4 Yellow { 1.00f, 0.84f, 0.10f, 1.f };
inline ImVec4 Red { 1.00f, 0.26f, 0.20f, 1.f };
} // namespace ShellPal

// ILION: colours of information values, the same in every theme (all dark): they mark a reading, never a state (the
// state keeps green / yellow / orange / red). Electric blue: multipliers (2X, 3X...), as in the FPS band below. Cyan:
// the final (output) resolution, apart from the internal one
inline ImVec4 InfoBlue { 0.25f, 0.70f, 1.00f, 1.f };
inline ImVec4 InfoCyan { 0.30f, 0.88f, 0.95f, 1.f };

// ILION: the band colour of a frame rate, as Home's FPS figure has always used it: under 60 red, 90 plain text, 111
// electric blue, 145 green, 200 yellow, else orange. One criterion for every place that colours an FPS figure
// The same scale of colours over a light ground: green, gold, orange and red that are read on it
inline ImVec4 LightGood { 0.13f, 0.42f, 0.09f, 1.f };
inline ImVec4 LightFair { 0.50f, 0.35f, 0.00f, 1.f };
inline ImVec4 LightHigh { 0.68f, 0.26f, 0.00f, 1.f };
inline ImVec4 LightBad { 0.72f, 0.11f, 0.09f, 1.f };
inline ImVec4 FpsBand(double fps)
{
    if (shellLight)
        return fps < 60 ? LightBad : fps < 90 ? ShellPal::Text : fps < 111 ? InfoBlue : fps < 145 ? LightGood : fps < 200 ? LightFair : LightHigh;
    // The new designs have an accent of their own: the bands keep the colours of always, whatever the accent is
    if (shellDesign != 0)
        return fps < 60    ? ImVec4(1.00f, 0.26f, 0.20f, 1.f)
               : fps < 90  ? ImVec4(0.93f, 0.95f, 0.92f, 1.f)
               : fps < 111 ? InfoBlue
               : fps < 145 ? ImVec4(0.69f, 1.00f, 0.10f, 1.f)
               : fps < 200 ? ImVec4(1.00f, 0.84f, 0.10f, 1.f)
                           : ImVec4(1.00f, 0.48f, 0.10f, 1.f);
    return fps < 60    ? ShellPal::Red
           : fps < 90  ? ShellPal::Text
           : fps < 111 ? InfoBlue
           : fps < 145 ? ShellPal::Green
           : fps < 200 ? ShellPal::Yellow
                       : ShellPal::Orange;
}

// ILION designs: pilots of their own colours whatever the accent is, what stands out in the information panel, and
// one scale for the figures that can be good or bad (green, yellow, orange, red). Load and power of the GPU are neither
inline ImVec4 PilotOn { 0.22f, 1.00f, 0.08f, 1.f };
inline ImVec4 PilotOff { 1.00f, 0.25f, 0.22f, 1.f };
inline ImVec4 InfoLime { 0.69f, 1.00f, 0.10f, 1.f };   // ILION's name
inline ImVec4 InfoGold { 1.00f, 0.76f, 0.22f, 1.f };   // the game being played
inline ImVec4 InfoAmber { 1.00f, 0.60f, 0.20f, 1.f };  // the resolution it is upscaled from
inline ImVec4 Level(double value, double good, double fair, double high)
{
    if (shellLight)
        return value < good ? LightGood : value < fair ? LightFair : value < high ? LightHigh : LightBad;
    return value < good   ? ImVec4(0.45f, 0.95f, 0.35f, 1.f)
           : value < fair ? ImVec4(1.00f, 0.84f, 0.10f, 1.f)
           : value < high ? ImVec4(1.00f, 0.55f, 0.15f, 1.f)
                          : ImVec4(1.00f, 0.30f, 0.25f, 1.f);
}
inline ImVec4 TempLevel(double c) { return Level(c, 65.0, 80.0, 90.0); }
inline ImVec4 HotspotLevel(double c) { return Level(c, 80.0, 95.0, 105.0); }
inline ImVec4 LoadLevel(double percent) { return Level(percent, 60.0, 80.0, 95.0); }
inline ImVec4 LatencyLevel(double ms) { return Level(ms, 25.0, 40.0, 60.0); }
inline ImVec4 UpscalerLevel(double ms) { return Level(ms, 3.0, 6.0, 10.0); }
// The colour of a frame generation multiplier: blue, amber, orange, red and a neon pink for 6X
inline ImVec4 MultiplierTone(int times)
{
    if (shellLight)
        return times <= 2 ? InfoBlue : times == 3 ? LightFair : times == 4 ? LightHigh : times == 5 ? LightBad : ImVec4(0.66f, 0.05f, 0.50f, 1.f);
    return times <= 2   ? InfoBlue
           : times == 3 ? ImVec4(1.00f, 0.76f, 0.10f, 1.f)
           : times == 4 ? ImVec4(1.00f, 0.45f, 0.12f, 1.f)
           : times == 5 ? ImVec4(1.00f, 0.18f, 0.18f, 1.f)
                        : ImVec4(1.00f, 0.16f, 0.82f, 1.f);
}
inline ImVec4 VramLevel(double gb) // as ILION has always told it: 8, 12 and 16 GB
{
    if (shellLight)
        return gb < 8.0 ? ShellPal::Text : gb <= 12.0 ? LightFair : gb <= 16.0 ? InfoBlue : LightBad;
    return gb < 8.0 ? ShellPal::Text : gb <= 12.0 ? ImVec4(1.00f, 0.84f, 0.10f, 1.f) : gb <= 16.0 ? InfoBlue : ImVec4(1.00f, 0.30f, 0.25f, 1.f);
}

// ILION dev.70: the theme of the new interface. 0 Industrial (the palette above, as approved), 1 Clean Olive (an olive
// palette, quieter: less glow around pilots and keys, no decorative stripes). Every component reads ShellPal,
// shellGlow and shellDecor, so the theme changes nothing else
inline float shellGlow = 1.0f; // strength of the halos and glows
inline bool shellDecor = true; // purely decorative parts (the diagonal stripes of the header)
inline bool shellLemonPilots = false; // ILION dev.72: Clean Olive's pilots (see ShellPilot)
// The option chosen of several: the accent of the style; in Clean Olive, whose accent is close to its ground, the bright green
inline ImVec4 Heading() { return White() ? ShellPal::Text : ShellPal::Green; } // the title of a panel
inline ImVec4 Chosen() { return shellLemonPilots ? PilotOn : ShellPal::Green; }

// ILION dev.72: the colour of a lit pilot. In Clean Olive a green pilot is lost against the olive palette: there the
// positive one (on, active, loaded) is a bright lemon and the waiting one (estimate, chosen but not running) a golden
// amber, set apart from it by hue and brightness. Red and orange keep their meaning. Only while the new interface
// draws, and only for the pilot colours themselves (texts, keys and switches keep the palette)
inline ImVec4 ShellPilot(const ImVec4& colour)
{
    if (!shell || !shellLemonPilots)
        return colour;
    const auto same = [&](const ImVec4& c) { return colour.x == c.x && colour.y == c.y && colour.z == c.z; };
    if (same(ShellPal::Green))
        return ImVec4(1.00f, 0.94f, 0.30f, colour.w); // lemon: relative luminance ~0.84, 13:1 or more against the olive panels
    if (same(ShellPal::Yellow))
        return ImVec4(1.00f, 0.69f, 0.16f, colour.w); // golden amber: ~0.52, 8:1 or more, a clearly different hue
    return colour;
}

// How dark the ground is: 0 the one of each style, down to -1 black, up to 1 lighter. Set before SetShellTheme
inline float shellGround = 0.0f;
inline void SetShellTheme(int theme)
{
    static int applied = 0; // ShellPal starts as Industrial
    static float ground = 0.0f;
    if (theme == applied && ground == shellGround)
        return;
    applied = theme;
    ground = shellGround;
    struct Ground
    {
        ~Ground()
        {
            if (shellGround == 0.0f)
                return;
            if (shellLight)
            {
                // The light ground: down to a middle grey, up to white, the letters as they are
                for (ImVec4* c : { &ShellPal::Bg, &ShellPal::Panel, &ShellPal::PanelHi, &ShellPal::Field, &ShellPal::Line })
                {
                    const float t = shellGround < 0.0f ? -shellGround * 0.20f : shellGround * 0.65f, to = shellGround < 0.0f ? 0.0f : 1.0f;
                    *c = ImVec4(c->x + (to - c->x) * t, c->y + (to - c->y) * t, c->z + (to - c->z) * t, 1.f);
                }
                return;
            }
            // Black at one end; at the other, a grey of the same tint. The letters go to white as the ground gets black
            for (ImVec4* c : { &ShellPal::Bg, &ShellPal::Panel, &ShellPal::PanelHi, &ShellPal::Field, &ShellPal::Line })
            {
                const bool edge = c == &ShellPal::Line, high = c == &ShellPal::PanelHi, bg = c == &ShellPal::Bg;
                if (shellGround < 0.0f)
                {
                    const float keep = 1.0f + shellGround * (bg ? 1.0f : edge ? 0.10f : high ? 0.30f : c == &ShellPal::Field ? 0.38f : 0.66f);
                    *c = ImVec4(c->x * keep, c->y * keep, c->z * keep, 1.f);
                }
                else
                {
                    const float more = 1.0f + shellGround * 1.1f, add = shellGround * 0.030f;
                    *c = ImVec4(ImMin(c->x * more + add, 0.42f), ImMin(c->y * more + add, 0.42f), ImMin(c->z * more + add, 0.46f), 1.f);
                }
            }
            const float white = ImAbs(shellGround) * 0.45f;
            for (ImVec4* c : { &ShellPal::Text, &ShellPal::Text2, &ShellPal::Dim })
                *c = ImVec4(c->x + (1.f - c->x) * white, c->y + (1.f - c->y) * white, c->z + (1.f - c->z) * white, 1.f);
        }
    } after;

    const auto hex = [](unsigned c) { return ImVec4(((c >> 16) & 255) / 255.f, ((c >> 8) & 255) / 255.f, (c & 255) / 255.f, 1.f); };
    // The colours of the figures are the same in every dark style
    shellLight = theme == 4;
    OnAccent = shellLight ? hex(0xF3F4F3) : ImVec4(0.05f, 0.08f, 0.09f, 1.f);
    InfoBlue = shellLight ? hex(0x0B5394) : ImVec4(0.25f, 0.70f, 1.00f, 1.f);
    RadioactiveAmber = shellLight ? hex(0x8A5A00) : ImVec4(1.f, 0.72f, 0.10f, 1.f); // darker on the white style, to be read
    InfoCyan = shellLight ? hex(0x005F6B) : ImVec4(0.30f, 0.88f, 0.95f, 1.f);
    PilotOn = shellLight ? hex(0x1C8A2B) : ImVec4(0.22f, 1.00f, 0.08f, 1.f);
    PilotOff = shellLight ? hex(0xBB2019) : ImVec4(1.00f, 0.25f, 0.22f, 1.f);
    InfoLime = shellLight ? hex(0x2E7416) : ImVec4(0.69f, 1.00f, 0.10f, 1.f);
    InfoGold = shellLight ? hex(0x7D5700) : ImVec4(1.00f, 0.76f, 0.22f, 1.f);
    InfoAmber = shellLight ? hex(0xA34000) : ImVec4(1.00f, 0.60f, 0.20f, 1.f);

    if (theme == 4 || theme == 6)
    {
        // White and orange: a white toned down to a light grey, black letters and a burnt orange. 6: the overlay over the
        // game with it, which stays dark to be read over any picture
        const bool light = theme == 4;
        ShellPal::Bg = hex(light ? 0xBDC3C5 : 0x121517);
        ShellPal::Panel = hex(light ? 0xD8DCDC : 0x1B2023);
        ShellPal::PanelHi = hex(light ? 0xC8CECF : 0x343B3F);
        ShellPal::Field = hex(light ? 0xC3C9CB : 0x262C30);
        ShellPal::Line = hex(light ? 0xAAB1B4 : 0x30373B);
        ShellPal::Text = hex(light ? 0x1B2023 : 0xF0F1F0);
        ShellPal::Text2 = hex(light ? 0x434B50 : 0xC6CBCD);
        ShellPal::Dim = hex(light ? 0x737C80 : 0x9AA2A5);
        ShellPal::Green = hex(light ? 0xAD3800 : 0xFF8A3D);
        ShellPal::Orange = light ? hex(0xA84300) : ImVec4(1.00f, 0.55f, 0.22f, 1.f);
        ShellPal::Yellow = light ? hex(0x865E00) : ImVec4(1.00f, 0.84f, 0.10f, 1.f);
        ShellPal::Red = light ? hex(0xB3201A) : ImVec4(1.00f, 0.38f, 0.33f, 1.f);
        shellGlow = 0.0f;
        shellDecor = false;
        shellLemonPilots = false;
    }
    else if (theme == 2 || theme == 3)
    {
        const bool green = theme == 2;
        ShellPal::Bg = hex(green ? 0x101213 : 0x0B0F16);
        ShellPal::Panel = hex(green ? 0x1A1D1F : 0x141A24);
        ShellPal::PanelHi = hex(green ? 0x34393C : 0x2E3A4E);
        ShellPal::Field = hex(green ? 0x25292B : 0x1F2836);
        ShellPal::Line = hex(green ? 0x2B2F31 : 0x263041);
        ShellPal::Text = hex(green ? 0xECEFEA : 0xF1F5FB);
        ShellPal::Text2 = hex(green ? 0xC3CAC4 : 0xC2CCDD);
        ShellPal::Dim = hex(green ? 0x9CA59E : 0x9BA7BB);
        ShellPal::Green = hex(green ? 0xA6D97A : 0x74ABFF);
        ShellPal::Orange = ImVec4(1.00f, 0.55f, 0.22f, 1.f);
        ShellPal::Yellow = ImVec4(1.00f, 0.84f, 0.10f, 1.f);
        ShellPal::Red = ImVec4(1.00f, 0.38f, 0.33f, 1.f);
        shellGlow = 0.0f;
        shellDecor = false;
        shellLemonPilots = false;
    }
    else if (theme == 1 || theme == 5) // 5: its menu in full, with the names a little lighter
    {
        ShellPal::Bg = ImVec4(0.078f, 0.090f, 0.059f, 1.f);
        ShellPal::Panel = ImVec4(0.106f, 0.122f, 0.082f, 1.f);
        ShellPal::PanelHi = ImVec4(0.132f, 0.152f, 0.102f, 1.f);
        ShellPal::Field = ImVec4(0.118f, 0.136f, 0.090f, 1.f);
        ShellPal::Line = ImVec4(0.200f, 0.227f, 0.149f, 1.f);
        ShellPal::Text = ImVec4(0.902f, 0.910f, 0.855f, 1.f);
        ShellPal::Text2 = theme == 5 ? ImVec4(0.735f, 0.755f, 0.640f, 1.f) : ImVec4(0.640f, 0.660f, 0.550f, 1.f);
        ShellPal::Dim = ImVec4(0.420f, 0.440f, 0.360f, 1.f);
        ShellPal::Green = ImVec4(0.710f, 0.790f, 0.353f, 1.f);
        ShellPal::Orange = ImVec4(0.790f, 0.510f, 0.243f, 1.f);
        ShellPal::Yellow = ImVec4(0.850f, 0.706f, 0.290f, 1.f);
        ShellPal::Red = ImVec4(0.800f, 0.290f, 0.239f, 1.f);
        shellGlow = 0.35f;
        shellDecor = false;
        shellLemonPilots = true;
    }
    else
    {
        ShellPal::Bg = ImVec4(0.035f, 0.041f, 0.038f, 1.f);
        ShellPal::Panel = ImVec4(0.058f, 0.068f, 0.062f, 1.f);
        ShellPal::PanelHi = ImVec4(0.078f, 0.092f, 0.083f, 1.f);
        ShellPal::Field = ImVec4(0.070f, 0.082f, 0.075f, 1.f);
        ShellPal::Line = ImVec4(0.15f, 0.19f, 0.16f, 1.f);
        ShellPal::Text = ImVec4(0.93f, 0.95f, 0.92f, 1.f);
        ShellPal::Text2 = ImVec4(0.62f, 0.67f, 0.62f, 1.f);
        ShellPal::Dim = ImVec4(0.38f, 0.42f, 0.39f, 1.f);
        ShellPal::Green = ImVec4(0.69f, 1.00f, 0.10f, 1.f);
        ShellPal::Orange = ImVec4(1.00f, 0.48f, 0.10f, 1.f);
        ShellPal::Yellow = ImVec4(1.00f, 0.84f, 0.10f, 1.f);
        ShellPal::Red = ImVec4(1.00f, 0.26f, 0.20f, 1.f);
        shellGlow = 1.0f;
        shellDecor = true;
        shellLemonPilots = false;
    }
}

inline ImVec4 ShellMix(const ImVec4& a, const ImVec4& b, float t)
{
    return ImVec4(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t, a.w + (b.w - a.w) * t);
}

// A pilot lamp of the new interface: halo, core and highlight when lit, a dark glass with a thin ring when out
inline void ShellLed(ImDrawList* draw, const ImVec2& c, float r, const ImVec4& color, bool lit, bool hovered = false)
{
    if (Design())
    {
        draw->AddCircleFilled(c, r, ImGui::GetColorU32(lit ? color : hovered ? ShellPal::Text2 : ShellMix(ShellPal::Field, ShellPal::Text2, 0.35f)));
        return;
    }

    // ILION dev.73: Clean Olive's lit lens: a short halo close to it, a thin dark rim that sets it off the olive, the
    // lens and a brighter core. Same size and place; Industrial keeps the drawing below
    if (lit && shell && shellLemonPilots)
    {
        for (int i = 3; i >= 1; i--)
            draw->AddCircleFilled(c, r + i * r * 0.35f, ImGui::GetColorU32(Alpha(color, 0.10f * (4 - i) * color.w)));
        draw->AddCircle(c, r + 1.0f, ImGui::GetColorU32(ImVec4(0, 0, 0, 0.55f)), 0, 1.5f);
        draw->AddCircleFilled(c, r, ImGui::GetColorU32(color));
        draw->AddCircleFilled(c, r * 0.5f, ImGui::GetColorU32(ShellMix(color, ImVec4(1, 1, 1, color.w), 0.55f)));
        draw->AddCircleFilled(ImVec2(c.x - r * 0.3f, c.y - r * 0.3f), r * 0.3f, ImGui::GetColorU32(ImVec4(1, 1, 1, 0.65f)));
        return;
    }

    if (lit)
    {
        for (int i = 4; i >= 1; i--)
            draw->AddCircleFilled(c, r + i * r * 0.55f, ImGui::GetColorU32(Alpha(color, 0.05f * (5 - i) * color.w * shellGlow)));
        draw->AddCircleFilled(c, r, ImGui::GetColorU32(color));
        draw->AddCircleFilled(ImVec2(c.x - r * 0.3f, c.y - r * 0.3f), r * 0.38f, ImGui::GetColorU32(ImVec4(1, 1, 1, 0.55f)));
    }
    else
    {
        draw->AddCircleFilled(c, r, ImGui::GetColorU32(ImVec4(0.12f, 0.14f, 0.13f, 1.f)));
        draw->AddCircle(c, r, ImGui::GetColorU32(hovered ? ShellMix(ShellPal::Line, ShellPal::Green, 0.5f) : ShellPal::Line), 0, 1.f);
    }
}

// A key of the new interface: a little relief, a lit edge when it is the chosen one
inline void ShellKey(ImDrawList* draw, const ImVec2& p, const ImVec2& q, bool on, bool hovered, bool down,
                     const ImVec4& accent = ShellPal::Green)
{
    if (Design())
    {
        const bool danger = &accent == &ShellPal::Red; // not a chosen one: only tinted
        if (White())
        {
            draw->AddRectFilled(p, q, ImGui::GetColorU32(on && !danger ? ShellPal::Text : on ? ShellMix(ShellPal::Panel, accent, hovered ? 0.25f : 0.12f) : down ? ShellPal::Field : hovered ? ShellPal::PanelHi : ShellPal::Panel), shellRound);
            if (!on || danger)
                draw->AddRect(p, q, ImGui::GetColorU32(danger && on ? accent : hovered ? ShellPal::Text : ShellPal::Dim), shellRound);
            return;
        }
        const ImVec4 fill = on ? danger ? ShellMix(ShellPal::Panel, accent, down ? 0.42f : hovered ? 0.36f : 0.26f)
                                        : ShellMix(accent, ShellPal::Text, down ? 0.3f : hovered ? 0.15f : 0.0f)
                               : down ? ShellMix(ShellPal::PanelHi, ShellPal::Text, 0.1f) : hovered ? ShellPal::PanelHi : ShellPal::Field;
        draw->AddRectFilled(p, q, ImGui::GetColorU32(fill), shellRound);
        return;
    }

    const float rounding = ImMax(2.0f, ImGui::GetStyle().FrameRounding);
    const ImVec4 top = on ? ShellMix(ShellPal::Panel, accent, 0.22f) : (hovered ? ShellPal::PanelHi : ShellPal::Field);
    const ImVec4 bottom = ShellMix(top, ImVec4(0, 0, 0, 1), down ? 0.1f : 0.35f);
    draw->AddRectFilledMultiColor(p, q, ImGui::GetColorU32(top), ImGui::GetColorU32(top), ImGui::GetColorU32(bottom),
                                  ImGui::GetColorU32(bottom));
    if (on)
        for (int i = 3; i >= 1; i--)
            draw->AddRect(ImVec2(p.x - i, p.y - i), ImVec2(q.x + i, q.y + i), ImGui::GetColorU32(Alpha(accent, 0.06f * (4 - i) * shellGlow)),
                          rounding + 1.0f, 0, 1.f);
    draw->AddRect(p, q, ImGui::GetColorU32(on ? accent : (hovered ? ShellMix(ShellPal::Line, accent, 0.4f) : ShellPal::Line)), rounding,
                  0, on ? 1.6f : 1.f);
    draw->AddLine(ImVec2(p.x + 2, p.y + 1), ImVec2(q.x - 2, p.y + 1), ImGui::GetColorU32(ImVec4(1, 1, 1, on ? 0.10f : 0.05f)));
}

// Strength of the brushed metal grain drawn over panels, lower on palettes where it would be too visible
inline float metalOpacity = 1.0f;

inline ImVec4 TitleAmber { 0.800f, 0.690f, 0.400f, 1.0f };
inline ImVec4 EdgeAmber { 0.224f, 1.000f, 0.078f, 1.0f };
inline ImVec4 TrimGold { 0.560f, 0.575f, 0.590f, 1.0f };
inline ImVec4 TrimTitanium { 0.560f, 0.575f, 0.590f, 1.0f };
inline ImVec4 StripeYellow { 0.800f, 0.670f, 0.110f, 1.0f };

// The three ILION palettes. Controls, layout and drawn parts are the same for all of them, only colours change.
//   0 ILION: 70s Soviet industrial, aged metal, steel trims (no brown frames), radioactive green lamps and tabs
//   1 Fallout: retro-futuristic phosphor green terminal
//   2 Light: light grey and plain, dark text
inline void SetPalette(int palette)
{
    struct Palette
    {
        ImVec4 graphiteDeep, graphite, panel, oliveDim, olive, oliveLit, olivePressed;
        ImVec4 metalDark, metal, metalLight, shadow;
        ImVec4 text, textDim, textTitle;
        ImVec4 lampGreen, lampGreenDim, lampAmber, lampRed, redDim, redLit;
        ImVec4 titleAmber, edge, trimGold, trimTitanium, stripe;
        float metal_;
    };

    static const Palette palettes[] = {
        { { 0.070f, 0.075f, 0.070f, 1 }, { 0.105f, 0.110f, 0.103f, 1 }, { 0.140f, 0.150f, 0.135f, 1 },
          { 0.185f, 0.205f, 0.150f, 1 }, { 0.255f, 0.285f, 0.195f, 1 }, { 0.340f, 0.380f, 0.250f, 1 },
          { 0.150f, 0.170f, 0.120f, 1 }, { 0.270f, 0.285f, 0.260f, 1 }, { 0.430f, 0.450f, 0.410f, 1 },
          { 0.640f, 0.660f, 0.610f, 1 }, { 0.020f, 0.022f, 0.020f, 1 }, { 0.870f, 0.885f, 0.810f, 1 },
          { 0.560f, 0.590f, 0.490f, 1 }, { 0.760f, 0.800f, 0.620f, 1 }, { 0.224f, 1.000f, 0.078f, 1 },
          { 0.150f, 0.520f, 0.090f, 1 }, { 1.000f, 0.690f, 0.000f, 1 }, { 0.800f, 0.000f, 0.000f, 1 },
          { 0.400f, 0.060f, 0.050f, 1 }, { 0.580f, 0.080f, 0.060f, 1 }, { 0.950f, 0.820f, 0.220f, 1 },
          { 0.224f, 1.000f, 0.078f, 1 }, { 0.560f, 0.575f, 0.590f, 1 }, { 0.560f, 0.575f, 0.590f, 1 },
          { 0.800f, 0.670f, 0.110f, 1 }, 1.0f },
        { { 0.012f, 0.020f, 0.012f, 1 }, { 0.020f, 0.035f, 0.022f, 1 }, { 0.030f, 0.050f, 0.032f, 1 },
          { 0.060f, 0.075f, 0.035f, 1 }, { 0.150f, 0.110f, 0.030f, 1 }, { 0.300f, 0.215f, 0.040f, 1 },
          { 0.380f, 0.270f, 0.040f, 1 }, { 0.090f, 0.200f, 0.110f, 1 }, { 0.180f, 0.420f, 0.220f, 1 },
          { 0.300f, 0.700f, 0.380f, 1 }, { 0.000f, 0.000f, 0.000f, 1 }, { 0.260f, 1.000f, 0.460f, 1 },
          { 0.160f, 0.640f, 0.310f, 1 }, { 1.000f, 0.720f, 0.150f, 1 }, { 1.000f, 0.690f, 0.080f, 1 },
          { 0.520f, 0.350f, 0.040f, 1 }, { 1.000f, 0.850f, 0.350f, 1 }, { 1.000f, 0.300f, 0.200f, 1 },
          { 0.300f, 0.060f, 0.040f, 1 }, { 0.500f, 0.100f, 0.060f, 1 }, { 1.000f, 0.720f, 0.150f, 1 },
          { 1.000f, 0.690f, 0.080f, 1 }, { 0.180f, 0.500f, 0.260f, 1 }, { 0.120f, 0.340f, 0.180f, 1 },
          { 1.000f, 0.690f, 0.080f, 1 }, 0.0f },
        // 2 Light: greys toned down so the window doesn't glare, the text keeps its contrast
        { { 0.700f, 0.714f, 0.730f, 1 }, { 0.752f, 0.763f, 0.776f, 1 }, { 0.815f, 0.822f, 0.831f, 1 },
          { 0.772f, 0.781f, 0.795f, 1 }, { 0.733f, 0.746f, 0.766f, 1 }, { 0.668f, 0.703f, 0.756f, 1 },
          { 0.632f, 0.659f, 0.703f, 1 }, { 0.676f, 0.690f, 0.708f, 1 }, { 0.640f, 0.665f, 0.700f, 1 },
          { 0.470f, 0.500f, 0.545f, 1 }, { 0.300f, 0.320f, 0.360f, 1 }, { 0.070f, 0.080f, 0.100f, 1 },
          { 0.270f, 0.295f, 0.335f, 1 }, { 0.090f, 0.200f, 0.360f, 1 }, { 0.070f, 0.400f, 0.700f, 1 },
          { 0.420f, 0.580f, 0.780f, 1 }, { 0.700f, 0.390f, 0.000f, 1 }, { 0.720f, 0.120f, 0.090f, 1 },
          { 0.900f, 0.780f, 0.770f, 1 }, { 0.860f, 0.640f, 0.620f, 1 }, { 0.090f, 0.200f, 0.360f, 1 },
          { 0.850f, 0.400f, 0.000f, 1 }, { 0.640f, 0.665f, 0.700f, 1 }, { 0.770f, 0.785f, 0.805f, 1 },
          { 0.070f, 0.400f, 0.700f, 1 }, 0.0f },
        // 3 Fallout: faded phosphor on a dark green tube, keys in dim phosphor, radioactive orange for names and edges
        { { 0.016f, 0.026f, 0.018f, 1 }, { 0.026f, 0.040f, 0.028f, 1 }, { 0.034f, 0.052f, 0.036f, 1 },
          { 0.075f, 0.115f, 0.072f, 1 }, { 0.115f, 0.175f, 0.105f, 1 }, { 0.170f, 0.260f, 0.150f, 1 },
          { 0.055f, 0.085f, 0.052f, 1 }, { 0.140f, 0.220f, 0.140f, 1 }, { 0.260f, 0.400f, 0.250f, 1 },
          { 0.420f, 0.620f, 0.400f, 1 }, { 0.000f, 0.000f, 0.000f, 1 }, { 0.580f, 0.820f, 0.520f, 1 },
          { 0.340f, 0.520f, 0.320f, 1 }, { 1.000f, 0.640f, 0.200f, 1 }, { 0.480f, 0.860f, 0.420f, 1 },
          { 0.220f, 0.400f, 0.200f, 1 }, { 1.000f, 0.820f, 0.200f, 1 }, { 0.900f, 0.360f, 0.240f, 1 },
          { 0.280f, 0.080f, 0.050f, 1 }, { 0.460f, 0.120f, 0.070f, 1 }, { 1.000f, 0.640f, 0.200f, 1 },
          { 1.000f, 0.600f, 0.160f, 1 }, { 0.360f, 0.560f, 0.340f, 1 }, { 0.220f, 0.340f, 0.210f, 1 },
          { 1.000f, 0.600f, 0.160f, 1 }, 0.0f },
    };

    const auto& p = palettes[palette >= 0 && palette < (int) std::size(palettes) ? palette : 0];

    GraphiteDeep = p.graphiteDeep;
    Graphite = p.graphite;
    Panel = p.panel;
    OliveDim = p.oliveDim;
    Olive = p.olive;
    OliveLit = p.oliveLit;
    OlivePressed = p.olivePressed;
    MetalDark = p.metalDark;
    Metal = p.metal;
    MetalLight = p.metalLight;
    Shadow = p.shadow;
    Text = p.text;
    TextDim = p.textDim;
    TextTitle = p.textTitle;
    LampGreen = p.lampGreen;
    LampGreenDim = p.lampGreenDim;
    LampAmber = p.lampAmber;
    LampRed = p.lampRed;
    RedDim = p.redDim;
    RedLit = p.redLit;
    TitleAmber = p.titleAmber;
    EdgeAmber = p.edge;
    TrimGold = p.trimGold;
    TrimTitanium = p.trimTitanium;
    StripeYellow = p.stripe;
    metalOpacity = p.metal_;
    skin = palette == 1 ? Skin::Terminal : palette == 2 ? Skin::Flat : palette == 3 ? Skin::Crt : Skin::Industrial;
}

// Every color and measure of the style. Frames get a light edge and a dark one a pixel below it, which is what
// gives buttons, drop-downs and sliders their relief without drawing anything extra.
inline void ApplyStyle(ImGuiStyle& style, float backgroundAlpha)
{
    style.WindowRounding = 0.0f;
    style.ChildRounding = 0.0f;
    style.FrameRounding = 1.0f;
    style.PopupRounding = 0.0f;
    style.ScrollbarRounding = 0.0f;
    style.GrabRounding = 1.0f;
    style.TabRounding = 0.0f;

    style.WindowTitleAlign = ImVec2(0.0f, 0.5f);

    style.WindowBorderSize = 1.0f;
    style.ChildBorderSize = 1.0f;
    style.PopupBorderSize = 1.0f;
    style.FrameBorderSize = 1.0f;
    style.TabBorderSize = 1.0f;

    style.ScrollbarSize = 12.0f;
    style.GrabMinSize = 12.0f;

    const float panelAlpha = backgroundAlpha >= 0.5f ? backgroundAlpha : 0.5f;

    ImVec4* c = style.Colors;

    c[ImGuiCol_Text] = Text;
    c[ImGuiCol_TextDisabled] = TextDim;
    c[ImGuiCol_TextLink] = LampGreen;

    c[ImGuiCol_WindowBg] = Alpha(Graphite, backgroundAlpha);
    c[ImGuiCol_ChildBg] = Alpha(Panel, panelAlpha * 0.55f);
    c[ImGuiCol_PopupBg] = Alpha(GraphiteDeep, 0.98f);
    c[ImGuiCol_MenuBarBg] = GraphiteDeep;
    c[ImGuiCol_DockingEmptyBg] = GraphiteDeep;

    c[ImGuiCol_Border] = Metal;
    c[ImGuiCol_BorderShadow] = Alpha(Shadow, 0.85f);

    c[ImGuiCol_FrameBg] = Alpha(GraphiteDeep, panelAlpha);
    c[ImGuiCol_FrameBgHovered] = OliveDim;
    c[ImGuiCol_FrameBgActive] = Olive;

    c[ImGuiCol_TitleBg] = OliveDim;
    c[ImGuiCol_TitleBgActive] = Olive;
    c[ImGuiCol_TitleBgCollapsed] = Alpha(OliveDim, 0.80f);

    c[ImGuiCol_ScrollbarBg] = Alpha(GraphiteDeep, panelAlpha);
    c[ImGuiCol_ScrollbarGrab] = MetalDark;
    c[ImGuiCol_ScrollbarGrabHovered] = Metal;
    c[ImGuiCol_ScrollbarGrabActive] = MetalLight;

    c[ImGuiCol_CheckMark] = LampGreen;
    c[ImGuiCol_SliderGrab] = Metal;
    c[ImGuiCol_SliderGrabActive] = MetalLight;
    c[ImGuiCol_InputTextCursor] = LampGreen;

    c[ImGuiCol_Button] = Olive;
    c[ImGuiCol_ButtonHovered] = OliveLit;
    c[ImGuiCol_ButtonActive] = OlivePressed;

    c[ImGuiCol_Header] = OliveDim;
    c[ImGuiCol_HeaderHovered] = Olive;
    c[ImGuiCol_HeaderActive] = OliveLit;

    c[ImGuiCol_Separator] = MetalDark;
    c[ImGuiCol_SeparatorHovered] = Metal;
    c[ImGuiCol_SeparatorActive] = MetalLight;

    c[ImGuiCol_ResizeGrip] = Alpha(MetalDark, 0.60f);
    c[ImGuiCol_ResizeGripHovered] = Metal;
    c[ImGuiCol_ResizeGripActive] = MetalLight;

    c[ImGuiCol_Tab] = GraphiteDeep;
    c[ImGuiCol_TabHovered] = OliveLit;
    c[ImGuiCol_TabSelected] = Olive;
    c[ImGuiCol_TabSelectedOverline] = LampGreen;
    c[ImGuiCol_TabDimmed] = GraphiteDeep;
    c[ImGuiCol_TabDimmedSelected] = OliveDim;
    c[ImGuiCol_TabDimmedSelectedOverline] = MetalDark;

    c[ImGuiCol_DockingPreview] = Alpha(OliveLit, 0.70f);

    c[ImGuiCol_PlotLines] = LampGreen;
    c[ImGuiCol_PlotLinesHovered] = LampAmber;
    c[ImGuiCol_PlotHistogram] = LampGreenDim;
    c[ImGuiCol_PlotHistogramHovered] = LampGreen;

    c[ImGuiCol_TableHeaderBg] = Olive;
    c[ImGuiCol_TableBorderStrong] = Metal;
    c[ImGuiCol_TableBorderLight] = MetalDark;
    c[ImGuiCol_TableRowBg] = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
    c[ImGuiCol_TableRowBgAlt] = ImVec4(1.0f, 1.0f, 1.0f, 0.035f);

    c[ImGuiCol_TreeLines] = MetalDark;
    c[ImGuiCol_TextSelectedBg] = Alpha(OliveLit, 0.60f);
    c[ImGuiCol_DragDropTarget] = LampAmber;
    c[ImGuiCol_NavCursor] = LampGreen;
    c[ImGuiCol_NavWindowingHighlight] = Alpha(LampGreen, 0.70f);
    c[ImGuiCol_NavWindowingDimBg] = ImVec4(0.0f, 0.0f, 0.0f, 0.25f);
    c[ImGuiCol_ModalWindowDimBg] = ImVec4(0.0f, 0.0f, 0.0f, 0.60f);

    if (TerminalLike())
    {
        // Square everything, one fine line round each part, amber where something can be pressed
        style.WindowRounding = style.ChildRounding = style.FrameRounding = style.PopupRounding = 0.0f;
        style.ScrollbarRounding = style.GrabRounding = style.TabRounding = 0.0f;

        // Fallout 2: the glass of the screen is rounded, its parts a little softer
        if (skin == Skin::Crt)
            style.WindowRounding = 12.0f;

        c[ImGuiCol_Border] = Alpha(TrimGold, 0.90f);
        c[ImGuiCol_BorderShadow] = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
        c[ImGuiCol_TitleBg] = c[ImGuiCol_TitleBgActive] = c[ImGuiCol_TitleBgCollapsed] = GraphiteDeep;
        c[ImGuiCol_Button] = OliveDim;
        c[ImGuiCol_ButtonHovered] = Olive;
        c[ImGuiCol_ButtonActive] = OliveLit;
        c[ImGuiCol_Header] = Alpha(LampGreen, 0.14f);
        c[ImGuiCol_HeaderHovered] = Alpha(LampGreen, 0.26f);
        c[ImGuiCol_HeaderActive] = Alpha(LampGreen, 0.40f);
        c[ImGuiCol_FrameBgHovered] = Alpha(LampGreen, 0.12f);
        c[ImGuiCol_FrameBgActive] = Alpha(LampGreen, 0.22f);
        c[ImGuiCol_SliderGrab] = LampGreenDim;
        c[ImGuiCol_SliderGrabActive] = LampGreen;
        c[ImGuiCol_TabSelected] = Alpha(LampGreen, 0.30f);
        c[ImGuiCol_TabHovered] = Alpha(LampGreen, 0.20f);
        c[ImGuiCol_TableHeaderBg] = Alpha(LampGreen, 0.16f);
        c[ImGuiCol_TableRowBgAlt] = Alpha(Text, 0.04f);
        c[ImGuiCol_TextSelectedBg] = Alpha(LampGreen, 0.35f);

        if (skin == Skin::Crt)
        {
            c[ImGuiCol_CheckMark] = ImVec4(1.00f, 0.60f, 0.16f, 1.0f);
            c[ImGuiCol_SliderGrabActive] = ImVec4(1.00f, 0.60f, 0.16f, 1.0f);
        }
    }
    else if (skin == Skin::Flat)
    {
        // Round, flat and borderless keys, thin lines, white panels on a light grey window
        style.WindowRounding = 8.0f;
        style.ChildRounding = 6.0f;
        style.FrameRounding = 4.0f;
        style.PopupRounding = 6.0f;
        style.GrabRounding = 4.0f;
        style.TabRounding = 4.0f;
        style.ScrollbarRounding = 6.0f;
        style.FrameBorderSize = 1.0f;
        style.TabBorderSize = 0.0f;

        // Grey surfaces in steps (window, cards, fields), every field with a fine border
        c[ImGuiCol_WindowBg] = Alpha(Graphite, backgroundAlpha >= 0.92f ? backgroundAlpha : 0.92f);
        c[ImGuiCol_ChildBg] = Panel;
        c[ImGuiCol_PopupBg] = Alpha(Panel, 0.99f);
        c[ImGuiCol_Border] = Metal;
        c[ImGuiCol_BorderShadow] = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
        c[ImGuiCol_FrameBg] = ImVec4(0.965f, 0.970f, 0.976f, 1.0f);
        c[ImGuiCol_TitleBg] = c[ImGuiCol_TitleBgActive] = c[ImGuiCol_TitleBgCollapsed] = GraphiteDeep;
        c[ImGuiCol_ScrollbarBg] = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
        c[ImGuiCol_Header] = Alpha(LampGreen, 0.10f);
        c[ImGuiCol_HeaderHovered] = Alpha(LampGreen, 0.16f);
        c[ImGuiCol_HeaderActive] = Alpha(LampGreen, 0.24f);
        c[ImGuiCol_SliderGrab] = LampGreen;
        c[ImGuiCol_SliderGrabActive] = Shade(LampGreen, 0.85f);
        c[ImGuiCol_TabSelected] = Panel;
        c[ImGuiCol_TableHeaderBg] = GraphiteDeep;
        c[ImGuiCol_TableRowBgAlt] = ImVec4(0.0f, 0.0f, 0.0f, 0.03f);
        c[ImGuiCol_TextSelectedBg] = Alpha(LampGreen, 0.25f);
        c[ImGuiCol_ModalWindowDimBg] = ImVec4(0.0f, 0.0f, 0.0f, 0.25f);

        // A few accents: the selected tab marked in radioactive orange, the graphs in a lively phosphor green
        c[ImGuiCol_TabSelectedOverline] = ImVec4(0.90f, 0.40f, 0.00f, 1.0f);
        c[ImGuiCol_PlotLines] = ImVec4(0.00f, 0.62f, 0.20f, 1.0f);
        c[ImGuiCol_PlotLinesHovered] = ImVec4(0.90f, 0.40f, 0.00f, 1.0f);
    }
}

// --- Drawn parts ---------------------------------------------------------------------------------------------


// Text as it is drawn on name plates and main keys: upper case, Spanish accents included. Only what is shown,
// never what identifies the control. Stops where the visible part of a label ends.
inline std::string Upper(const char* text)
{
    const char* end = ImGui::FindRenderedTextEnd(text);
    std::string out(text, end);

    if (Design()) // the new designs write names as they are, not in capitals
        return out;

    for (size_t i = 0; i < out.size(); i++)
    {
        const unsigned char c = (unsigned char) out[i];

        if (c >= 'a' && c <= 'z')
        {
            out[i] = (char) (c - 32);
        }
        else if (c == 0xC3 && i + 1 < out.size())
        {
            // U+00E0..U+00FE are the lower case of U+00C0..U+00DE, except the division sign
            const unsigned char next = (unsigned char) out[i + 1];

            if (next >= 0xA0 && next <= 0xBE && next != 0xB7)
                out[i + 1] = (char) (next - 0x20);

            i++;
        }
    }

    return out;
}

// What a pilot lamp tells with its colour
enum class Lamp
{
    Green,   // on, or an action that starts something
    Amber,   // an action that stores something
    Red,     // an action that stops or removes something
    Neutral, // any other action
};

inline ImVec4 LampColor(Lamp kind)
{
    switch (kind)
    {
    case Lamp::Amber:
        return LampAmber;
    case Lamp::Red:
        return ImVec4(1.0f, 0.13f, 0.10f, 1.0f);
    case Lamp::Neutral:
        return skin == Skin::Flat ? MetalLight : TerminalLike() ? LampAmber : ImVec4(0.80f, 0.83f, 0.76f, 1.0f);
    default:
        // Fallout 2: what is on glows in retro orange, the rest keeps the faded phosphor
        return skin == Skin::Crt ? ImVec4(1.00f, 0.60f, 0.16f, 1.0f) : LampGreen;
    }
}

// A round pilot lamp behind glass in a metal ring. Lit: its colour with the light gathered in the middle and a
// faint halo. Out: the same glass dark. Only drawn for a state that exists.
inline void DrawLamp(ImDrawList* draw, const ImVec2& center, float radius, bool lit, bool hovered = false,
                     bool held = false, Lamp kind = Lamp::Green, const ImVec4* tint = nullptr)
{
    const ImVec4 color = tint ? *tint : LampColor(kind);

    if (shell)
    {
        const ImVec4 led = tint ? *tint
                           : kind == Lamp::Amber ? ShellPal::Yellow
                           : kind == Lamp::Red   ? ShellPal::Red
                           : kind == Lamp::Neutral ? ShellPal::Text2
                                                 : ShellPal::Green;
        ShellLed(draw, center, ImMax(2.5f, ImFloor(radius * 0.62f)), ShellPilot(led), lit, hovered);
        return;
    }

    // Fallout 2: a round phosphor dot; lit it glows on the glass, out it is a dim ring
    if (skin == Skin::Crt)
    {
        const float dot = ImFloor(radius * 0.50f);

        if (lit)
        {
            draw->AddCircleFilled(center, dot * 2.1f, ImGui::GetColorU32(Alpha(color, 0.10f)));
            draw->AddCircleFilled(center, dot * 1.5f, ImGui::GetColorU32(Alpha(color, 0.18f)));
            draw->AddCircleFilled(center, dot, ImGui::GetColorU32(Alpha(color, held ? 0.70f : 1.0f)));
        }
        else
        {
            draw->AddCircle(center, dot, ImGui::GetColorU32(Alpha(color, hovered ? 0.95f : 0.50f)), 0, 1.2f);
        }

        return;
    }

    // Terminal: a square indicator, lit filled, out only its outline
    if (TerminalLike())
    {
        const float half = ImFloor(radius * 0.62f);
        const ImVec2 a(center.x - half, center.y - half), b(center.x + half, center.y + half);

        draw->AddRect(a, b, ImGui::GetColorU32(Alpha(color, hovered ? 1.0f : lit ? 0.95f : 0.55f)), 0.0f, 0, 1.0f);

        if (lit)
            draw->AddRectFilled(ImVec2(a.x + 2.0f, a.y + 2.0f), ImVec2(b.x - 2.0f, b.y - 2.0f),
                                ImGui::GetColorU32(Alpha(color, held ? 0.70f : 1.0f)));

        return;
    }

    // Flat: a small dot, filled when on, a thin ring when off
    if (skin == Skin::Flat)
    {
        const float dot = ImFloor(radius * 0.48f);

        if (lit)
            draw->AddCircleFilled(center, dot, ImGui::GetColorU32(Alpha(color, held ? 0.75f : 1.0f)));
        else
            draw->AddCircle(center, dot, ImGui::GetColorU32(hovered ? MetalLight : Metal), 0, 1.2f);

        return;
    }

    // Light spilled on the panel around a lit lamp
    if (lit)
    {
        draw->AddCircleFilled(center, radius * 1.35f, ImGui::GetColorU32(Alpha(color, 0.07f)));
        draw->AddCircleFilled(center, radius * 1.18f, ImGui::GetColorU32(Alpha(color, 0.12f)));
    }

    // Ring: its seat, the metal lit from above, the dark gap between metal and glass
    draw->AddCircleFilled(center, radius, ImGui::GetColorU32(Shadow));
    draw->AddCircleFilled(center, radius - 1.0f, ImGui::GetColorU32(hovered ? MetalLight : Metal));
    draw->AddCircleFilled(ImVec2(center.x, center.y + radius * 0.10f), radius - 1.5f, ImGui::GetColorU32(MetalDark));
    draw->AddCircleFilled(center, radius * 0.74f, ImGui::GetColorU32(GraphiteDeep));

    // Glass, darker at its rim
    const float glass = radius * 0.64f;
    const ImVec2 shine(center.x - glass * 0.30f, center.y - glass * 0.30f);

    if (lit)
    {
        const float power = held ? 0.70f : 1.0f;

        draw->AddCircleFilled(center, glass, ImGui::GetColorU32(Shade(color, 0.50f * power)));
        draw->AddCircleFilled(center, glass * 0.86f, ImGui::GetColorU32(Shade(color, 0.78f * power)));
        draw->AddCircleFilled(center, glass * 0.68f, ImGui::GetColorU32(Shade(color, power)));
        draw->AddCircleFilled(center, glass * 0.42f,
                              ImGui::GetColorU32(ImVec4(color.x * 0.5f + 0.5f, color.y * 0.5f + 0.5f, color.z * 0.5f + 0.5f, 0.80f * power)));
        draw->AddCircleFilled(shine, glass * 0.18f, ImGui::GetColorU32(ImVec4(1.0f, 1.0f, 0.95f, 0.85f)));
    }
    else
    {
        const ImVec4 dark = kind == Lamp::Green ? OliveDim : Shade(color, 0.22f);

        draw->AddCircleFilled(center, glass, ImGui::GetColorU32(Shade(dark, held ? 1.3f : 0.75f)));
        draw->AddCircleFilled(center, glass * 0.72f, ImGui::GetColorU32(Shade(dark, held ? 1.5f : 1.0f)));
        draw->AddCircleFilled(shine, glass * 0.18f, ImGui::GetColorU32(Alpha(MetalLight, 0.20f)));
    }
}

// The head of a slotted screw
inline void DrawScrew(ImDrawList* draw, const ImVec2& center, float radius)
{
    if (skin != Skin::Industrial)
        return;

    draw->AddCircleFilled(center, radius + 1.0f, ImGui::GetColorU32(Alpha(Shadow, 0.85f)));
    draw->AddCircleFilled(center, radius, ImGui::GetColorU32(MetalDark));
    draw->AddCircleFilled(ImVec2(center.x - radius * 0.2f, center.y - radius * 0.2f), radius * 0.62f,
                          ImGui::GetColorU32(Alpha(Metal, 0.75f)));
    draw->AddLine(ImVec2(center.x - radius * 0.62f, center.y + radius * 0.62f),
                  ImVec2(center.x + radius * 0.62f, center.y - radius * 0.62f), ImGui::GetColorU32(Shadow), 1.0f);
}

// The edge of a main panel: a metal frame with a dark seam, and a screw in every corner
inline void DrawChamferFrame(ImDrawList* draw, const ImVec2& min, const ImVec2& max, float cut, ImU32 color, float thickness);

inline void DrawPanelFrame(ImDrawList* draw, const ImVec2& min, const ImVec2& max, bool screws, float scale = 1.0f)
{
    if (shell)
    {
        draw->AddRect(min, max, ImGui::GetColorU32(ShellPal::Line), Design() ? shellRound : 4.0f * scale);
        return;
    }

    // Fallout 2: a double line with cut corners
    if (skin == Skin::Crt)
    {
        DrawChamferFrame(draw, min, max, 6.0f, ImGui::GetColorU32(Alpha(TrimGold, 0.90f)), 1.0f);
        DrawChamferFrame(draw, ImVec2(min.x + 3.0f, min.y + 3.0f), ImVec2(max.x - 3.0f, max.y - 3.0f), 4.0f,
                         ImGui::GetColorU32(Alpha(TrimTitanium, 0.70f)), 1.0f);
        return;
    }

    if (TerminalLike())
    {
        draw->AddRect(min, max, ImGui::GetColorU32(Alpha(TrimGold, 0.90f)));
        return;
    }

    if (skin == Skin::Flat)
    {
        draw->AddRect(min, max, ImGui::GetColorU32(MetalDark), 6.0f);
        return;
    }

    draw->AddRect(ImVec2(min.x + 1.0f, min.y + 1.0f), ImVec2(max.x + 1.0f, max.y + 1.0f),
                  ImGui::GetColorU32(Alpha(Shadow, 0.85f)));
    draw->AddRect(min, max, ImGui::GetColorU32(Metal));
    draw->AddRect(ImVec2(min.x + 2.0f, min.y + 2.0f), ImVec2(max.x - 2.0f, max.y - 2.0f), ImGui::GetColorU32(Alpha(Shadow, 0.70f)));

    if (!screws)
        return;

    const float radius = ImFloor(2.5f * scale + 0.5f);
    const float inset = ImFloor(6.0f * scale);

    DrawScrew(draw, ImVec2(min.x + inset, min.y + inset), radius);
    DrawScrew(draw, ImVec2(max.x - inset, min.y + inset), radius);
    DrawScrew(draw, ImVec2(min.x + inset, max.y - inset), radius);
    DrawScrew(draw, ImVec2(max.x - inset, max.y - inset), radius);
}

// Screws of the window being drawn, in the corners of its body. Not where a scrollbar takes the corner.
inline void DrawWindowScrews(float scale = 1.0f)
{
    if (!industrial || skin != Skin::Industrial)
        return;

    ImGuiWindow* window = ImGui::GetCurrentWindow();

    if (window->ScrollbarY || window->ScrollbarX || window->SkipItems)
        return;

    const float top = window->Pos.y + window->TitleBarHeight;
    const float radius = ImFloor(2.5f * scale + 0.5f);
    const float inset = ImFloor(5.0f * scale);

    ImDrawList* draw = window->DrawList;

    draw->PushClipRect(window->Pos, ImVec2(window->Pos.x + window->Size.x, window->Pos.y + window->Size.y), false);
    DrawScrew(draw, ImVec2(window->Pos.x + inset, top + inset), radius);
    DrawScrew(draw, ImVec2(window->Pos.x + window->Size.x - inset, top + inset), radius);
    DrawScrew(draw, ImVec2(window->Pos.x + inset, window->Pos.y + window->Size.y - inset), radius);
    DrawScrew(draw, ImVec2(window->Pos.x + window->Size.x - inset, window->Pos.y + window->Size.y - inset), radius);
    draw->PopClipRect();
}

// A key: a cap seated in a dark metal frame, lit from above. Raised, its lower edge shows its thickness; under
// the pointer the cap brightens; held, it sinks into the frame with the shade of the frame falling on it.
inline void ChamferPoints(ImVec2 points[8], const ImVec2& min, const ImVec2& max, float cut);

inline void DrawKey(ImDrawList* draw, const ImRect& bounds, const ImVec4& face, bool hovered, bool down)
{
    // New interface: the key of the approved design. A key pushed in the active colour is the chosen one; the red
    // keys of things that can't be undone keep a red edge
    if (shell)
    {
        const ImVec4 active = ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive);
        const bool red = face.x > 0.30f && face.y < face.x * 0.4f && face.z < face.x * 0.4f;
        const bool on = !down && face.x == active.x && face.y == active.y && face.z == active.z;
        ShellKey(draw, bounds.Min, bounds.Max, on || red, hovered, down, red ? ShellPal::Red : ShellPal::Green);
        return;
    }

    // Fallout 2: a key with cut corners, dim phosphor fill, its edge turns amber under the pointer
    if (skin == Skin::Crt)
    {
        ImVec2 points[8];
        const float cut = ImMin(4.0f, ImFloor((bounds.Max.y - bounds.Min.y) * 0.25f));

        ChamferPoints(points, bounds.Min, bounds.Max, cut);
        draw->AddConvexPolyFilled(points, 8, ImGui::GetColorU32(down ? Shade(face, 1.50f) : hovered ? Shade(face, 1.22f) : face));
        draw->AddPolyline(points, 8, ImGui::GetColorU32(hovered || down ? LampAmber : Alpha(TrimGold, 0.85f)), ImDrawFlags_Closed,
                          hovered ? 1.5f : 1.0f);
        return;
    }

    // Terminal: a dark box with an amber line, filled more under the pointer and when held
    if (TerminalLike())
    {
        draw->AddRectFilled(bounds.Min, bounds.Max, ImGui::GetColorU32(down ? Shade(face, 1.45f) : hovered ? Shade(face, 1.20f) : face));
        draw->AddRect(bounds.Min, bounds.Max, ImGui::GetColorU32(Alpha(LampGreen, hovered || down ? 1.0f : 0.60f)), 0.0f, 0,
                      hovered ? 1.5f : 1.0f);
        return;
    }

    // Flat: a filled rounded rectangle, a little darker under the pointer and when held, no relief
    if (skin == Skin::Flat)
    {
        draw->AddRectFilled(bounds.Min, bounds.Max, ImGui::GetColorU32(down ? Shade(face, 0.90f) : hovered ? Shade(face, 0.95f) : face), 4.0f);
        draw->AddRect(bounds.Min, bounds.Max, ImGui::GetColorU32(hovered || down ? LampGreen : Metal), 4.0f);
        return;
    }

    // Frame and the gap the cap moves in
    draw->AddRectFilled(bounds.Min, bounds.Max, ImGui::GetColorU32(Shadow), 2.0f);
    draw->AddRect(bounds.Min, bounds.Max, ImGui::GetColorU32(hovered ? MetalLight : Metal), 2.0f);
    draw->AddRect(ImVec2(bounds.Min.x + 1.0f, bounds.Min.y + 1.0f), ImVec2(bounds.Max.x - 1.0f, bounds.Max.y - 1.0f),
                  ImGui::GetColorU32(MetalDark), 1.0f);

    const ImVec2 capMin(bounds.Min.x + 3.0f, bounds.Min.y + 3.0f);
    const ImVec2 capMax(bounds.Max.x - 3.0f, bounds.Max.y - 3.0f);

    const ImVec4 lit = hovered && !down ? Shade(face, 1.12f) : face;
    const ImU32 light = ImGui::GetColorU32(Alpha(MetalLight, hovered ? 0.75f : 0.55f));
    const ImU32 shade = ImGui::GetColorU32(Alpha(Shadow, 0.85f));

    if (down)
    {
        // Sunk: darker, the shade of the frame along its upper and left edges
        const ImU32 upper = ImGui::GetColorU32(Shade(lit, 0.70f));
        const ImU32 lower = ImGui::GetColorU32(Shade(lit, 0.95f));

        draw->AddRectFilledMultiColor(capMin, capMax, upper, upper, lower, lower);
        draw->AddRectFilled(capMin, ImVec2(capMax.x, capMin.y + 2.0f), shade);
        draw->AddRectFilled(capMin, ImVec2(capMin.x + 2.0f, capMax.y), shade);
        draw->AddLine(ImVec2(capMin.x, capMax.y - 1.0f), ImVec2(capMax.x, capMax.y - 1.0f), light);
        return;
    }

    // Raised: lighter towards the top, a light edge above and at the left, its thickness below and at the right
    const ImU32 upper = ImGui::GetColorU32(Shade(lit, 1.25f));
    const ImU32 lower = ImGui::GetColorU32(Shade(lit, 0.76f));

    draw->AddRectFilledMultiColor(capMin, capMax, upper, upper, lower, lower);
    draw->AddLine(capMin, ImVec2(capMax.x - 1.0f, capMin.y), light);
    draw->AddLine(capMin, ImVec2(capMin.x, capMax.y - 1.0f), light);
    draw->AddRectFilled(ImVec2(capMin.x, capMax.y - 2.0f), capMax, shade);
    draw->AddLine(ImVec2(capMax.x - 1.0f, capMin.y), ImVec2(capMax.x - 1.0f, capMax.y), shade);
}

// A recess in the panel: dark, with the shade at the top and the light at the bottom
inline void DrawWell(ImDrawList* draw, const ImVec2& min, const ImVec2& max, bool hovered = false)
{
    if (shell)
    {
        if (White())
        {
            // No box: the value over a line
            if (hovered)
                draw->AddRectFilled(min, max, ImGui::GetColorU32(ShellPal::PanelHi), shellRound);
            draw->AddLine(ImVec2(min.x, max.y - 1.0f), ImVec2(max.x, max.y - 1.0f), ImGui::GetColorU32(hovered ? ShellPal::Text : ShellPal::Dim), 1.0f);
            return;
        }
        const float rounding = Design() ? shellRound : ImMax(2.0f, ImGui::GetStyle().FrameRounding);
        draw->AddRectFilled(min, max, ImGui::GetColorU32(hovered ? ShellPal::PanelHi : ShellPal::Field), rounding);
        if (!Design())
            draw->AddRect(min, max, ImGui::GetColorU32(hovered ? ShellMix(ShellPal::Line, ShellPal::Green, 0.4f) : ShellPal::Line), rounding);
        return;
    }

    // Fallout 2: a dark field between two brackets
    if (skin == Skin::Crt)
    {
        const ImU32 edge = ImGui::GetColorU32(Alpha(hovered ? LampAmber : TrimGold, hovered ? 0.95f : 0.80f));
        const float arm = ImMin(5.0f, (max.x - min.x) * 0.2f);

        draw->AddRectFilled(min, max, ImGui::GetColorU32(Alpha(GraphiteDeep, 0.95f)));
        draw->AddLine(ImVec2(min.x, min.y), ImVec2(min.x, max.y), edge);
        draw->AddLine(ImVec2(min.x, min.y), ImVec2(min.x + arm, min.y), edge);
        draw->AddLine(ImVec2(min.x, max.y - 1.0f), ImVec2(min.x + arm, max.y - 1.0f), edge);
        draw->AddLine(ImVec2(max.x - 1.0f, min.y), ImVec2(max.x - 1.0f, max.y), edge);
        draw->AddLine(ImVec2(max.x - arm, min.y), ImVec2(max.x, min.y), edge);
        draw->AddLine(ImVec2(max.x - arm, max.y - 1.0f), ImVec2(max.x, max.y - 1.0f), edge);
        return;
    }

    // Terminal: an input line, dark with an amber underline
    if (TerminalLike())
    {
        draw->AddRectFilled(min, max, ImGui::GetColorU32(Alpha(GraphiteDeep, 0.95f)));
        draw->AddLine(ImVec2(min.x, max.y - 1.0f), ImVec2(max.x, max.y - 1.0f), ImGui::GetColorU32(Alpha(LampGreen, hovered ? 0.95f : 0.50f)));
        return;
    }

    // Flat: a white field with a thin border
    if (skin == Skin::Flat)
    {
        draw->AddRectFilled(min, max, ImGui::GetColorU32(ImVec4(0.965f, 0.970f, 0.976f, 1.0f)), 4.0f);
        draw->AddRect(min, max, ImGui::GetColorU32(hovered ? LampGreen : Metal), 4.0f);
        return;
    }

    draw->AddRectFilled(min, max, ImGui::GetColorU32(Alpha(GraphiteDeep, 0.92f)), 1.0f);
    draw->AddLine(min, ImVec2(max.x - 1.0f, min.y), ImGui::GetColorU32(Shadow));
    draw->AddLine(min, ImVec2(min.x, max.y - 1.0f), ImGui::GetColorU32(Shadow));
    draw->AddLine(ImVec2(min.x, max.y - 1.0f), ImVec2(max.x, max.y - 1.0f), ImGui::GetColorU32(hovered ? MetalLight : Metal));
    draw->AddLine(ImVec2(max.x - 1.0f, min.y), ImVec2(max.x - 1.0f, max.y), ImGui::GetColorU32(hovered ? Metal : MetalDark));
}

#include "ilion_tiles.inl"

// --- Controls ------------------------------------------------------------------------------------------------
// Each one takes and returns what the ImGui control it stands in for does, with the same id.

// On/off option: a pilot lamp in a recessed plate with the name of the option. The lamp is the state.
// The switch of the new interface: a lever with its pilot at the end it is set to, the name after it
inline bool ShellSwitch(const char* label, bool* value, const bool* activity, const ImVec4* tint)
{
    ImGuiWindow* window = ImGui::GetCurrentWindow();

    if (window->SkipItems)
        return false;

    const ImGuiStyle& style = ImGui::GetStyle();
    const ImGuiID id = window->GetID(label);
    const ImVec2 labelSize = ImGui::CalcTextSize(label, nullptr, true);
    const float height = ImGui::GetFrameHeight();
    const float trackH = ImFloor(height * 0.86f);
    const float trackW = ImFloor(trackH * 2.0f);
    const ImVec2 pos = window->DC.CursorPos;
    const float width = trackW + (labelSize.x > 0.0f ? style.ItemInnerSpacing.x * 1.5f + labelSize.x : 0.0f);
    const ImRect bounds(pos, ImVec2(pos.x + width, pos.y + height));

    ImGui::ItemSize(bounds, style.FramePadding.y);

    if (!ImGui::ItemAdd(bounds, id))
        return false;

    bool hovered = false, held = false;
    const bool pressed = ImGui::ButtonBehavior(bounds, id, &hovered, &held);

    if (pressed)
    {
        *value = !*value;
        ImGui::MarkItemEdited(id);
    }

    ImGui::RenderNavCursor(bounds, id);

    const ImVec4 accent = tint ? *tint : activity ? ShellPal::Yellow : ShellPal::Green;
    const bool lit = activity ? *activity : *value;
    const ImVec2 t0(pos.x, pos.y + ImFloor((height - trackH) * 0.5f)), t1(pos.x + trackW, t0.y + trackH);
    ImDrawList* draw = window->DrawList;
    if (White())
    {
        draw->AddRectFilled(t0, t1, ImGui::GetColorU32(*value ? ShellMix(ShellPal::Field, accent, lit ? 1.0f : 0.55f) : hovered ? ShellPal::Text2 : ShellPal::Dim), shellRound);
        const float in = ImMax(2.0f, ImFloor(trackH * 0.12f)), side = trackH - in * 2.0f, x = *value ? t1.x - in - side : t0.x + in;
        draw->AddRectFilled(ImVec2(x, t0.y + in), ImVec2(x + side, t1.y - in), ImGui::GetColorU32(OnAccent), shellRound * 0.6f);
        if (labelSize.x > 0.0f)
            ImGui::RenderText(ImVec2(pos.x + trackW + style.ItemInnerSpacing.x * 1.5f, pos.y + style.FramePadding.y), label);
        return pressed;
    }
    if (Design())
    {
        // Filled with the accent when on; an activity that isn't running yet leaves it half lit
        draw->AddRectFilled(t0, t1, ImGui::GetColorU32(*value ? ShellMix(ShellPal::Field, accent, lit ? 1.0f : 0.45f)
                                                              : ShellMix(ShellPal::Field, ShellPal::Text2, hovered ? 0.35f : 0.2f)), trackH * 0.5f);
        const float k = ImFloor(trackH * 0.5f);
        draw->AddCircleFilled(ImVec2(*value ? t1.x - k : t0.x + k, (t0.y + t1.y) * 0.5f), trackH * 0.36f,
                              ImGui::GetColorU32(*value ? OnAccent : ShellPal::Text));
        if (labelSize.x > 0.0f)
            ImGui::RenderText(ImVec2(pos.x + trackW + style.ItemInnerSpacing.x * 1.5f, pos.y + style.FramePadding.y), label);
        return pressed;
    }
    draw->AddRectFilled(t0, t1, ImGui::GetColorU32(*value ? ShellMix(ShellPal::Bg, accent, 0.25f) : ShellPal::Bg), trackH * 0.5f);
    draw->AddRect(t0, t1,
                  ImGui::GetColorU32(*value ? accent : hovered ? ShellMix(ShellPal::Line, accent, 0.4f) : ShellPal::Line),
                  trackH * 0.5f, 0, 1.3f);
    const float knob = ImFloor(trackH * 0.5f);
    ShellLed(draw, ImVec2(*value ? t1.x - knob : t0.x + knob, (t0.y + t1.y) * 0.5f), ImFloor(trackH * 0.29f), accent, lit, hovered);

    if (labelSize.x > 0.0f)
        ImGui::RenderText(ImVec2(pos.x + trackW + style.ItemInnerSpacing.x * 1.5f, pos.y + style.FramePadding.y), label);

    return pressed;
}

inline bool Switch(const char* label, bool* value, const bool* activity = nullptr, const ImVec4* tint = nullptr)
{
    if (shell)
        return ShellSwitch(label, value, activity, tint);

    ImGuiWindow* window = ImGui::GetCurrentWindow();

    if (window->SkipItems)
        return false;

    ImGuiContext& g = *GImGui;
    const ImGuiStyle& style = g.Style;
    const ImGuiID id = window->GetID(label);
    const ImVec2 labelSize = ImGui::CalcTextSize(label, nullptr, true);

    const float height = ImGui::GetFrameHeight();
    const ImVec2 pos = window->DC.CursorPos;
    const float pad = ImFloor(height * 0.22f);
    const float width = height + (labelSize.x > 0.0f ? style.ItemInnerSpacing.x + labelSize.x + pad * 2.0f : 0.0f);

    const ImRect bounds(pos, ImVec2(pos.x + width, pos.y + height));

    ImGui::ItemSize(bounds, style.FramePadding.y);

    if (!ImGui::ItemAdd(bounds, id))
        return false;

    bool hovered = false, held = false;
    const bool pressed = ImGui::ButtonBehavior(bounds, id, &hovered, &held);

    if (pressed)
    {
        *value = !*value;
        ImGui::MarkItemEdited(id);
    }

    ImGui::RenderNavCursor(bounds, id);

    const bool lit = activity ? *activity : *value;
    const ImVec4 lampColor = tint ? *tint : LampGreen;
    if (skin == Skin::Flat)
    {
        // A switch: a rounded track, the accent colour when on, with a white knob at its end
        const float trackHeight = ImFloor(height * 0.56f);
        const float trackWidth = ImFloor(height * 0.96f);
        const ImVec2 trackMin(pos.x + ImFloor((height - trackWidth) * 0.5f), pos.y + ImFloor((height - trackHeight) * 0.5f));
        const ImVec2 trackMax(trackMin.x + trackWidth, trackMin.y + trackHeight);
        const float knob = trackHeight * 0.5f - 2.0f;
        const float knobX = *value ? trackMax.x - trackHeight * 0.5f : trackMin.x + trackHeight * 0.5f;

        window->DrawList->AddRectFilled(trackMin, trackMax,
                                        ImGui::GetColorU32(lit ? (hovered ? Shade(lampColor, 0.92f) : lampColor) : (hovered ? Metal : MetalDark)),
                                        trackHeight * 0.5f);
        window->DrawList->AddCircleFilled(ImVec2(knobX, (trackMin.y + trackMax.y) * 0.5f), knob, ImGui::GetColorU32(ImVec4(1.0f, 1.0f, 1.0f, 1.0f)));
    }
    else
    {
        if (labelSize.x > 0.0f)
            DrawWell(window->DrawList, bounds.Min, bounds.Max, hovered);

        DrawLamp(window->DrawList, ImVec2(ImFloor(pos.x + height * 0.5f), ImFloor(pos.y + height * 0.5f)),
                 ImFloor(height * 0.5f) - 2.0f, lit, hovered, held, activity ? Lamp::Amber : Lamp::Green, tint);
    }

    if (labelSize.x > 0.0f)
        ImGui::RenderText(ImVec2(pos.x + height + style.ItemInnerSpacing.x, pos.y + style.FramePadding.y), label);

    return pressed;
}

// The on/off control of the theme in use
inline bool Checkbox(const char* label, bool* value, const bool* activity = nullptr, const ImVec4* tint = nullptr)
{
    if (Tiles::On())
        return Tiles::Switch(label, value);

    if (industrial) return Switch(label, value, activity, tint);
    if (!activity) return ImGui::Checkbox(label, value);
    ImGui::PushStyleColor(ImGuiCol_CheckMark, ImVec4(0, 0, 0, 0));
    const bool changed = ImGui::Checkbox(label, value);
    ImGui::PopStyleColor();
    const auto min = ImGui::GetItemRectMin();
    const float h = ImGui::GetFrameHeight();
    DrawLamp(ImGui::GetWindowDrawList(), ImVec2(min.x + h * 0.5f, min.y + h * 0.5f),
             h * 0.5f - 2.f, *activity, ImGui::IsItemHovered(), ImGui::IsItemActive(), Lamp::Amber, tint);
    return changed;
}

// The button of the theme in use. Same size as ImGui::Button, the colours pushed for a button apply to its cap.
inline bool Button(const char* label, const ImVec2& sizeArg = ImVec2(0.0f, 0.0f))
{
    if (Tiles::On())
    {
        Tiles::Block block(label, true, true);
        const bool lit = Tiles::page.lit;
        Tiles::page.lit = false;
        if (!block.shown)
            return false;
        if (lit) // what it starts is running
            for (const ImGuiCol colour : { ImGuiCol_Button, ImGuiCol_ButtonHovered })
                ImGui::PushStyleColor(colour, ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive));
        const bool pressed = Button(label, ImVec2(block.control.GetWidth(), block.control.GetHeight()));
        if (lit)
            ImGui::PopStyleColor(2);
        return pressed;
    }

    if (!industrial)
        return ImGui::Button(label, sizeArg);

    ImGuiWindow* window = ImGui::GetCurrentWindow();

    if (window->SkipItems)
        return false;

    // A name longer than its key goes in a smaller letter, the key keeps its size
    if (const float given = sizeArg.x > 0.0f ? sizeArg.x : rowKeyExact; given > 0.0f && Design())
    {
        const std::string text(label, ImGui::FindRenderedTextEnd(label));
        const float room = given - ImGui::GetFontSize() * 0.8f;
        const float fitted = Tiles::FitSize(ImGui::GetFont(), ImGui::GetFontSize(), ImGui::GetFontSize() * 0.6f, room, text.c_str());
        if (fitted < ImGui::GetFontSize())
        {
            const float height = sizeArg.y > 0.0f ? sizeArg.y : ImGui::GetFrameHeight();
            ImGui::PushFont(ImGui::GetFont(), fitted);
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(2.0f, ImMax(0.0f, (height - ImGui::GetFontSize()) * 0.5f)));
            const bool pressed = Button(label, ImVec2(given, height));
            ImGui::PopStyleVar();
            ImGui::PopFont();
            return pressed;
        }
    }

    ImGuiContext& g = *GImGui;
    const ImGuiStyle& style = g.Style;
    const ImGuiID id = window->GetID(label);
    const ImVec2 labelSize = ImGui::CalcTextSize(label, nullptr, true);

    const ImVec2 pos = window->DC.CursorPos;
    const ImVec2 size = ImGui::CalcItemSize(sizeArg, KeyWidth(labelSize.x + style.FramePadding.x * 2.0f),
                                            labelSize.y + style.FramePadding.y * 2.0f);
    const ImRect bounds(pos, ImVec2(pos.x + size.x, pos.y + size.y));

    ImGui::ItemSize(size, style.FramePadding.y);

    if (!ImGui::ItemAdd(bounds, id))
        return false;

    bool hovered = false, held = false;
    const bool pressed = ImGui::ButtonBehavior(bounds, id, &hovered, &held);
    const bool down = held && hovered;

    ImGui::RenderNavCursor(bounds, id);

    DrawKey(window->DrawList, bounds,
            ImGui::GetStyleColorVec4(down ? ImGuiCol_ButtonActive : hovered ? ImGuiCol_ButtonHovered : ImGuiCol_Button),
            hovered, down);

    const float sink = down && !Design() ? 1.0f : 0.0f;

    // The chosen key of the new designs is filled with the accent: its name goes dark (the test of DrawKey)
    const ImVec4 face = ImGui::GetStyleColorVec4(hovered ? ImGuiCol_ButtonHovered : ImGuiCol_Button), chosen = ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive);
    const bool filled = Design() && !down && face.x == chosen.x && face.y == chosen.y && face.z == chosen.z;
    if (filled)
        ImGui::PushStyleColor(ImGuiCol_Text, OnAccent);
    ImGui::RenderTextClipped(ImVec2(bounds.Min.x + style.FramePadding.x + sink, bounds.Min.y + style.FramePadding.y + sink),
                             ImVec2(bounds.Max.x - style.FramePadding.x + sink, bounds.Max.y - style.FramePadding.y + sink),
                             label, nullptr, &labelSize, Design() ? ImVec2(0.5f, 0.5f) : style.ButtonTextAlign, &bounds);
    if (filled)
        ImGui::PopStyleColor();

    return pressed;
}

// Width a main key takes, to know whether it still fits on the line
inline float LampButtonWidth(const char* label)
{
    const ImGuiStyle& style = ImGui::GetStyle();

    if (!industrial)
        return ImGui::CalcTextSize(label, nullptr, true).x + style.FramePadding.x * 2.0f;

    const float height = ImFloor(ImGui::GetFrameHeight() * 1.45f);

    return KeyWidth(height + ImGui::CalcTextSize(Upper(label).c_str()).x + style.FramePadding.x * 2.0f + style.ItemInnerSpacing.x);
}

// A main key of a module: taller, its name in upper case and a pilot lamp in the colour of what it does. The
// lamp is lit while the key can be pressed and out while it is disabled. The plain button in the classic theme.
inline bool LampButton(const char* label, Lamp kind = Lamp::Neutral)
{
    if (Tiles::On() || (rowKeyExact > 0.0f && Design()))
        return Button(label);

    if (!industrial)
        return ImGui::Button(label);

    ImGuiWindow* window = ImGui::GetCurrentWindow();

    if (window->SkipItems)
        return false;

    ImGuiContext& g = *GImGui;
    const ImGuiID id = window->GetID(label);
    const std::string text = Upper(label);
    const ImVec2 textSize = ImGui::CalcTextSize(text.c_str());

    const float height = ImFloor(ImGui::GetFrameHeight() * 1.45f);
    const ImVec2 pos = window->DC.CursorPos;
    const ImVec2 size(LampButtonWidth(label), height);
    const ImRect bounds(pos, ImVec2(pos.x + size.x, pos.y + size.y));

    ImGui::ItemSize(size, (height - textSize.y) * 0.5f);

    if (!ImGui::ItemAdd(bounds, id))
        return false;

    const bool available = (g.LastItemData.ItemFlags & ImGuiItemFlags_Disabled) == 0;

    bool hovered = false, held = false;
    const bool pressed = ImGui::ButtonBehavior(bounds, id, &hovered, &held);
    const bool down = held && hovered;

    ImGui::RenderNavCursor(bounds, id);

    DrawKey(window->DrawList, bounds,
            ImGui::GetStyleColorVec4(down ? ImGuiCol_ButtonActive : hovered ? ImGuiCol_ButtonHovered : ImGuiCol_Button),
            hovered, down);

    const float sink = down ? 1.0f : 0.0f;

    DrawLamp(window->DrawList, ImVec2(ImFloor(pos.x + height * 0.5f) + sink, ImFloor(pos.y + height * 0.5f) + sink),
             ImFloor(height * 0.5f) - 5.0f, available, hovered, down, kind);

    window->DrawList->AddText(ImVec2(pos.x + height + sink, pos.y + (height - textSize.y) * 0.5f + sink),
                              ImGui::GetColorU32(ImGuiCol_Text), text.c_str());

    return pressed;
}

// A key of something that can't be undone: red, with a red lamp. The plain button in the classic theme.
inline bool DangerButton(const char* label)
{
    if (Tiles::On())
        return Button(label);

    if (!industrial)
        return ImGui::Button(label);

    ImGui::PushStyleColor(ImGuiCol_Button, RedDim);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, RedLit);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, LampRed);

    const bool pressed = LampButton(label, Lamp::Red);

    ImGui::PopStyleColor(3);

    return pressed;
}

// Stays on the line when the next main key fits in what is left of it, starts a new line when it doesn't.
// In the classic theme it is ImGui::SameLine and nothing else.
inline void SameLineIfFits(const char* nextLabel, float spacing = -1.0f)
{
    if (rowKeyExact > 0.0f && Design())
    {
        ImGui::SameLine();
        return;
    }

    if (!industrial)
    {
        ImGui::SameLine(0.0f, spacing);
        return;
    }

    const ImGuiWindow* window = ImGui::GetCurrentWindow();
    const float gap = spacing < 0.0f ? ImGui::GetStyle().ItemSpacing.x : spacing;

    if (window->DC.CursorPosPrevLine.x + gap + LampButtonWidth(nextLabel) <= window->WorkRect.Max.x)
        ImGui::SameLine(0.0f, spacing);
}

// Rail and cursor of a slider between min and max: a groove with a scale of marks, lit up to where the value is,
// and a metal cursor with a grip that rides on it. fraction is where the value is between its limits.
inline void DrawSliderRail(ImDrawList* draw, const ImVec2& min, const ImVec2& max, float fraction, float grabSize, bool hovered,
                           bool active)
{
    const ImGuiStyle& style = ImGui::GetStyle();

    fraction = ImClamp(fraction, 0.0f, 1.0f);
    grabSize = ImClamp(grabSize, style.GrabMinSize, ImMax(style.GrabMinSize, max.x - min.x - 4.0f));

    const float center = ImFloor(ImLerp(min.x + 2.0f + grabSize * 0.5f, max.x - 2.0f - grabSize * 0.5f, fraction));
    const float middle = ImFloor((min.y + max.y) * 0.5f);

    // New interface: a rail lit in green up to the value and a knob with a glow
    if (shell)
    {
        const float rail = ImMax(2.0f, ImFloor((max.y - min.y) * 0.13f));
        const float knob = ImMax(4.0f, ImFloor((max.y - min.y) * 0.30f));
        const ImVec2 r0(min.x + 2.0f, middle - rail), r1(max.x - 2.0f, middle + rail);
        if (White())
        {
            draw->AddRectFilled(ImVec2(r0.x, middle - 1.5f), ImVec2(r1.x, middle + 1.5f), ImGui::GetColorU32(ShellPal::Dim));
            if (center > r0.x)
                draw->AddRectFilled(ImVec2(r0.x, middle - 2.5f), ImVec2(center, middle + 2.5f), ImGui::GetColorU32(ShellPal::Green));
            const float half = ImFloor(knob * 0.55f), tall = hovered || active ? knob * 1.15f : knob;
            draw->AddRectFilled(ImVec2(center - half, middle - tall), ImVec2(center + half, middle + tall), ImGui::GetColorU32(ShellPal::Text), shellRound * 0.6f);
            return;
        }
        if (Design())
        {
            draw->AddRectFilled(r0, r1, ImGui::GetColorU32(ShellMix(ShellPal::Field, ShellPal::Text2, 0.2f)), rail);
            if (center > r0.x)
                draw->AddRectFilled(r0, ImVec2(center, r1.y), ImGui::GetColorU32(ShellPal::Green), rail);
            draw->AddCircleFilled(ImVec2(center, middle), hovered || active ? knob * 1.12f : knob, ImGui::GetColorU32(ShellPal::Text));
            return;
        }
        draw->AddRectFilled(r0, r1, ImGui::GetColorU32(ShellPal::Line), rail);
        if (center > r0.x)
            draw->AddRectFilledMultiColor(r0, ImVec2(center, r1.y), ImGui::GetColorU32(ShellMix(ShellPal::Green, ShellPal::Bg, 0.4f)),
                                          ImGui::GetColorU32(ShellPal::Green), ImGui::GetColorU32(ShellPal::Green),
                                          ImGui::GetColorU32(ShellMix(ShellPal::Green, ShellPal::Bg, 0.4f)));
        const ImVec2 k(center, (float) middle);
        for (int i = 3; i >= 1; i--)
            draw->AddCircleFilled(k, knob + i * knob * 0.3f, ImGui::GetColorU32(Alpha(ShellPal::Green, (hovered || active ? 0.09f : 0.06f) * (4 - i) * shellGlow)));
        draw->AddCircleFilled(k, knob, ImGui::GetColorU32(ImVec4(0.92f, 0.98f, 0.85f, 1)));
        draw->AddCircle(k, knob, ImGui::GetColorU32(ShellPal::Green), 0, 2.f);
        return;
    }

    // Terminal: a dotted track, amber up to the value, a block for the cursor
    if (TerminalLike())
    {
        for (float x = min.x + 2.0f; x < max.x - 2.0f; x += 4.0f)
            draw->AddRectFilled(ImVec2(x, middle), ImVec2(x + 1.0f, middle + 1.0f), ImGui::GetColorU32(Alpha(TextDim, 0.80f)));

        draw->AddRectFilled(ImVec2(min.x + 2.0f, middle - 1.0f), ImVec2(center, middle + 2.0f), ImGui::GetColorU32(active ? LampGreen : LampGreenDim));
        draw->AddRectFilled(ImVec2(center - 3.0f, min.y + 3.0f), ImVec2(center + 3.0f, max.y - 3.0f),
                            ImGui::GetColorU32(hovered || active ? LampGreen : Alpha(LampGreen, 0.80f)));
        return;
    }

    // Flat: a thin rounded track, the accent up to the value, a round white knob
    if (skin == Skin::Flat)
    {
        const float knob = ImFloor((max.y - min.y) * 0.30f);

        draw->AddRectFilled(ImVec2(min.x + 2.0f, middle - 2.0f), ImVec2(max.x - 2.0f, middle + 2.0f), ImGui::GetColorU32(MetalDark), 2.0f);
        draw->AddRectFilled(ImVec2(min.x + 2.0f, middle - 2.0f), ImVec2(center, middle + 2.0f), ImGui::GetColorU32(LampGreen), 2.0f);
        draw->AddCircleFilled(ImVec2(center, middle), knob, ImGui::GetColorU32(ImVec4(1.0f, 1.0f, 1.0f, 1.0f)));
        draw->AddCircle(ImVec2(center, middle), knob, ImGui::GetColorU32(hovered || active ? LampGreen : Metal), 0, 1.5f);
        return;
    }
    const float groove = ImMax(2.0f, ImFloor((max.y - min.y) * 0.13f));
    const float left = min.x + 2.0f + grabSize * 0.5f;
    const float right = max.x - 2.0f - grabSize * 0.5f;

    // Scale: a mark every tenth of the travel, longer at the ends and in the middle
    for (int i = 0; i <= 10; i++)
    {
        const float x = ImFloor(ImLerp(left, right, i / 10.0f));
        const float length = i % 5 == 0 ? groove + 4.0f : groove + 2.0f;

        draw->AddLine(ImVec2(x, middle - length), ImVec2(x, middle - groove - 1.0f), ImGui::GetColorU32(Alpha(Metal, 0.75f)));
    }

    // Groove, with the shade at its upper edge and the light at the lower one
    draw->AddRectFilled(ImVec2(min.x + 2.0f, middle - groove), ImVec2(max.x - 2.0f, middle + groove), ImGui::GetColorU32(Shadow), 1.0f);
    draw->AddLine(ImVec2(min.x + 2.0f, middle + groove), ImVec2(max.x - 2.0f, middle + groove),
                  ImGui::GetColorU32(Alpha(Metal, hovered ? 0.95f : 0.65f)));
    draw->AddRectFilled(ImVec2(min.x + 3.0f, middle - groove + 1.0f), ImVec2(center, middle + groove - 1.0f),
                        ImGui::GetColorU32(active ? LampGreen : LampGreenDim));

    // Cursor
    const ImVec2 cursorMin(center - grabSize * 0.5f, min.y + 1.0f);
    const ImVec2 cursorMax(center + grabSize * 0.5f, max.y - 1.0f);
    const ImVec4 body = active ? MetalLight : hovered ? Shade(Metal, 1.15f) : Metal;

    draw->AddRectFilled(ImVec2(cursorMin.x + 1.0f, cursorMin.y + 2.0f), ImVec2(cursorMax.x + 1.0f, cursorMax.y + 1.0f),
                        ImGui::GetColorU32(Alpha(Shadow, 0.70f)), 1.0f);
    draw->AddRectFilledMultiColor(cursorMin, cursorMax, ImGui::GetColorU32(Shade(body, 1.25f)), ImGui::GetColorU32(Shade(body, 1.25f)),
                                  ImGui::GetColorU32(Shade(body, 0.70f)), ImGui::GetColorU32(Shade(body, 0.70f)));
    draw->AddRect(cursorMin, cursorMax, ImGui::GetColorU32(Shadow), 1.0f);
    draw->AddLine(ImVec2(cursorMin.x + 1.0f, cursorMin.y + 1.0f), ImVec2(cursorMax.x - 2.0f, cursorMin.y + 1.0f),
                  ImGui::GetColorU32(Alpha(MetalLight, 0.90f)));

    // Grip, and the line that marks the value
    draw->AddLine(ImVec2(center, cursorMin.y + 2.0f), ImVec2(center, cursorMax.y - 2.0f), ImGui::GetColorU32(Shadow));

    if (grabSize >= 10.0f)
    {
        draw->AddLine(ImVec2(center - 3.0f, cursorMin.y + 4.0f), ImVec2(center - 3.0f, cursorMax.y - 4.0f),
                      ImGui::GetColorU32(Alpha(Shadow, 0.55f)));
        draw->AddLine(ImVec2(center + 3.0f, cursorMin.y + 4.0f), ImVec2(center + 3.0f, cursorMax.y - 4.0f),
                      ImGui::GetColorU32(Alpha(Shadow, 0.55f)));
    }
}

// A slider as a physical control: rail and cursor at the left, the value in a small display of its own next to
// them, then the name. The ImGui slider passed in keeps doing all the work over the rail, with what it would draw
// made invisible, so dragging, the keyboard, typing a value in and what it returns are its own. The whole control
// takes the same room on its line as the stock one.
template <typename SliderCall>
inline bool PhysicalSlider(const char* label, float fraction, float stepCount, const char* valueText, SliderCall slider)
{
    ImGuiWindow* window = ImGui::GetCurrentWindow();
    ImGuiContext& g = *GImGui;
    const ImGuiID id = window->GetID(label);

    // While a value is being typed in, the field of ImGui is what has to be seen
    if (window->SkipItems || ImGui::TempInputIsActive(id))
        return slider();

    const ImGuiStyle& style = g.Style;
    const float width = ImGui::CalcItemWidth();
    const float height = ImGui::GetFrameHeight();
    const float valueFont = Design() ? Tiles::FitSize(ImGui::GetFont(), ImGui::GetFontSize(), ImGui::GetFontSize() * 0.55f, width * 0.5f - ImGui::GetFontSize() * 0.8f, valueText)
                                    : ImGui::GetFontSize();
    const ImVec2 valueSize = ImGui::GetFont()->CalcTextSizeA(valueFont, FLT_MAX, 0.0f, valueText);
    const float display = ImFloor(ImClamp(valueSize.x + style.FramePadding.x * 2.0f, Design() ? ImMin(height * 2.4f, width * 0.42f) : height * 2.4f, width * 0.5f));
    const float rail = width - display - style.ItemInnerSpacing.x;

    // No room for the parts: the stock slider
    if (rail < height * (Design() ? 1.2f : 2.0f))
        return slider();

    const bool active = g.ActiveId == id;
    const bool hovered = active || g.HoveredIdPreviousFrame == id;

    const ImVec2 min = window->DC.CursorPos;
    const ImVec2 railMax(min.x + rail, min.y + height);
    const ImVec2 displayMin(railMax.x + style.ItemInnerSpacing.x, min.y);
    const ImVec2 displayMax(displayMin.x + display, min.y + height);

    const float grab = stepCount > 0.0f ? (rail - 4.0f) / stepCount : style.GrabMinSize;

    DrawSliderRail(window->DrawList, min, railMax, fraction, grab, hovered, active);

    // Display of the value
    DrawWell(window->DrawList, displayMin, displayMax, hovered);
    window->DrawList->PushClipRect(displayMin, displayMax, true);
    window->DrawList->AddText(ImGui::GetFont(), valueFont, ImVec2(ImFloor(displayMin.x + (display - valueSize.x) * 0.5f), ImFloor(min.y + style.FramePadding.y + (ImGui::GetFontSize() - valueFont) * 0.5f)),
                              ImGui::GetColorU32(Design() ? ShellPal::Text : LampGreen), valueText);
    window->DrawList->PopClipRect();

    // Name, where the stock slider writes it
    const char* labelEnd = ImGui::FindRenderedTextEnd(label);

    if (labelEnd != label)
    {
        window->DrawList->AddText(ImVec2(displayMax.x + style.ItemInnerSpacing.x, min.y + style.FramePadding.y),
                                  ImGui::GetColorU32(ImGuiCol_Text), label, labelEnd);
    }

    bool changed = false;

    {
        const ImVec4 none(0.0f, 0.0f, 0.0f, 0.0f);

        for (const ImGuiCol color : { ImGuiCol_FrameBg, ImGuiCol_FrameBgHovered, ImGuiCol_FrameBgActive, ImGuiCol_SliderGrab,
                                      ImGuiCol_SliderGrabActive, ImGuiCol_Border, ImGuiCol_BorderShadow, ImGuiCol_Text })
            ImGui::PushStyleColor(color, none);

        ImGui::SetNextItemWidth(rail);
        changed = slider();

        ImGui::PopStyleColor(8);
    }

    // The display takes room on the line the stock slider doesn't know about. The slider stays the last item,
    // tooltips and whatever asks about it afterwards see it and not the filler.
    const ImGuiLastItemData item = g.LastItemData;

    ImGui::SameLine(0.0f, 0.0f);
    ImGui::Dummy(ImVec2(display + style.ItemInnerSpacing.x, height));

    g.LastItemData = item;

    return changed;
}

inline bool SliderFloat(const char* label, float* value, float min, float max, const char* format = "%.3f",
                        ImGuiSliderFlags flags = 0)
{
    if (Tiles::On())
    {
        Tiles::Block block(label);
        return block.shown && SliderFloat(Tiles::Bare(label).c_str(), value, min, max, format, flags);
    }

    // A logarithmic scale puts the cursor somewhere else, that one keeps the stock look
    // but in the pages of blocks, where its place is worked out as ImGui does from zero
    const bool logarithmic = (flags & ImGuiSliderFlags_Logarithmic) != 0, blocks = Tiles::page.on && Tiles::page.inside && min == 0.0f;
    if (!industrial || max <= min || (logarithmic && !blocks))
        return ImGui::SliderFloat(label, value, min, max, format, flags);

    char text[64];
    ImFormatString(text, IM_ARRAYSIZE(text), format != nullptr ? format : "%.3f", *value);
    if (logarithmic)
    {
        const float least = ImPow(0.1f, (float) ImParseFormatPrecision(format, 3));
        const float at = *value <= least || max <= least ? 0.0f : ImClamp(ImLog(*value / least) / ImLog(max / least), 0.0f, 1.0f);
        return PhysicalSlider(label, at, 0.0f, text, [&]() { return ImGui::SliderFloat(label, value, min, max, format, flags); });
    }

    return PhysicalSlider(label, (*value - min) / (max - min), 0.0f, text,
                          [&]() { return ImGui::SliderFloat(label, value, min, max, format, flags); });
}

// A figure to type with its keys, a block of its own in the pages of blocks
inline bool InputInt(const char* label, int* value, int step = 1, int fast = 100, ImGuiInputTextFlags flags = 0)
{
    if (!Tiles::On())
        return ImGui::InputInt(label, value, step, fast, flags);
    Tiles::Block block(label);
    return block.shown && ImGui::InputInt(Tiles::Bare(label).c_str(), value, step, fast, flags);
}
inline bool InputFloat(const char* label, float* value, float step = 0.0f, float fast = 0.0f, const char* format = "%.3f", ImGuiInputTextFlags flags = 0)
{
    if (!Tiles::On())
        return ImGui::InputFloat(label, value, step, fast, format, flags);
    Tiles::Block block(label);
    return block.shown && ImGui::InputFloat(Tiles::Bare(label).c_str(), value, step, fast, format, flags);
}
// Controls that keep ImGui's own look outside the pages of blocks
inline bool RawCheckbox(const char* label, bool* value) { return Tiles::On() ? Checkbox(label, value) : ImGui::Checkbox(label, value); }
inline bool RawButton(const char* label) { return Tiles::On() ? Button(label) : ImGui::Button(label); }
inline bool RawSliderFloat(const char* label, float* value, float min, float max, const char* format = "%.3f", ImGuiSliderFlags flags = 0)
{
    return Tiles::On() ? SliderFloat(label, value, min, max, format, flags) : ImGui::SliderFloat(label, value, min, max, format, flags);
}
// A branch of options, with its content in view in the pages of blocks
inline bool TreeNode(const char* label) { return Tiles::On() ? Tiles::page.open : ImGui::TreeNode(label); }
inline void TreePop()
{
    if (!Tiles::On())
        ImGui::TreePop();
}

inline bool SliderInt(const char* label, int* value, int min, int max, const char* format = "%d", ImGuiSliderFlags flags = 0)
{
    if (Tiles::On())
    {
        Tiles::Block block(label);
        return block.shown && SliderInt(Tiles::Bare(label).c_str(), value, min, max, format, flags);
    }

    if (!industrial || max <= min || (flags & ImGuiSliderFlags_Logarithmic) != 0)
        return ImGui::SliderInt(label, value, min, max, format, flags);

    char text[64];
    ImFormatString(text, IM_ARRAYSIZE(text), format != nullptr ? format : "%d", *value);

    // Whole numbers get a cursor as wide as one step, as ImGui does
    return PhysicalSlider(label, (float) (*value - min) / (float) (max - min), (float) (max - min + 1), text,
                          [&]() { return ImGui::SliderInt(label, value, min, max, format, flags); });
}

// The drop-down as a selector set into the panel: a recessed window with what is selected in green and a key
// with the arrow next to it. ImGui's own combo does the work with its field and its button made invisible; what
// it would write as the selected value is written here instead, the list it opens is its own.
// previewColour (optional, ILION): the colour of the chosen value only, e.g. the FSR 4 model in radioactive yellow;
// the label and the field keep the theme's
// accent / accentColour (dev.51-exp4): a part of the preview drawn in another colour
// ILION dev.61: a drop-down list of the new interface opens under its field, at least as wide as it and never wider than
// a reasonable column (long names are clipped in the list, the full name is in its tooltip), nor taller than the menu
inline void ShellComboLimit(const char* label)
{
    if (!shell || (GImGui->NextWindowData.HasFlags & ImGuiNextWindowDataFlags_HasSizeConstraint) != 0)
        return;

    ImGuiWindow* window = ImGui::GetCurrentWindow();
    const float fs = ImGui::GetFontSize();
    const float width = ImGui::CalcItemWidth();
    const float maxHeight = fs * 24.0f;

    // The room of the window that holds it: the new interface keeps its INFO band clear
    const ImGuiWindow* root = window->RootWindow;
    const bool mainWindow = root != nullptr && std::strstr(root->Name, "IlionShell") != nullptr;
    const float top = root != nullptr ? root->Pos.y + fs * 0.5f : 0.0f;
    const float bottom = root != nullptr ? root->Pos.y + root->Size.y - (Design() ? fs * 1.0f : mainWindow ? fs * 6.8f : fs * 0.5f) : ImGui::GetIO().DisplaySize.y;
    const float fieldTop = window->DC.CursorPos.y;
    const float below = bottom - (fieldTop + ImGui::GetFrameHeight());
    const float above = fieldTop - top;

    float height = ImMin(maxHeight, below);

    // Not enough room under the field: the list opens upwards, its bottom on the field's top
    if (below < ImMin(maxHeight, fs * (Design() ? 18.0f : 9.0f)) && above > below)
    {
        height = ImMin(maxHeight, above);
        const ImGuiID popup = ImHashStr("##ComboPopup", 0, window->GetID(label));
        if (ImGui::IsPopupOpen(popup, ImGuiPopupFlags_None))
            ImGui::SetNextWindowPos(ImVec2(window->DC.CursorPos.x, fieldTop), ImGuiCond_Always, ImVec2(0.0f, 1.0f));
    }

    ImGui::SetNextWindowSizeConstraints(ImVec2(width, 0.0f), ImVec2(ImMax(width, fs * 26.0f), ImMax(fs * 4.0f, height)));
}

// ILION v1.4.0: a value longer than its field ends in "..." inside the field instead of being cut through a letter at
// its edge (narrow columns, long names, any language). UTF-8 safe; the full name stays in the list
inline std::string FitText(const char* text, float maxWidth)
{
    if (text == nullptr || maxWidth <= 0.0f || ImGui::CalcTextSize(text).x <= maxWidth)
        return text != nullptr ? text : "";

    const float dots = ImGui::CalcTextSize("...").x;
    std::string fitted(text);
    while (!fitted.empty())
    {
        // Drop one whole UTF-8 character (and the spaces before it)
        size_t cut = fitted.size() - 1;
        while (cut > 0 && (static_cast<unsigned char>(fitted[cut]) & 0xC0) == 0x80)
            cut--;
        fitted.resize(cut);
        while (!fitted.empty() && fitted.back() == ' ')
            fitted.pop_back();
        if (ImGui::CalcTextSize(fitted.c_str()).x + dots <= maxWidth)
            break;
    }
    return fitted + "...";
}

inline bool BeginCombo(const char* label, const char* preview, ImGuiComboFlags flags = 0, const ImVec4* previewColour = nullptr,
                       const char* accent = nullptr, const ImVec4* accentColour = nullptr)
{
    if (Tiles::On())
    {
        Tiles::Block block(label);
        if (!block.shown)
            return false;
        // The whole name of what is chosen, in a smaller letter when it is long; without its remark when even so it is cut
        const float room = block.control.GetWidth() - ImGui::GetFrameHeight() - ImGui::GetStyle().FramePadding.x * 2.6f;
        std::string brief;
        if (preview != nullptr)
            brief.assign(preview, ImGui::FindRenderedTextEnd(preview));
        preview = brief.c_str();
        if (ImGui::GetFont()->CalcTextSizeA(ImGui::GetFontSize() * 0.86f, FLT_MAX, 0.0f, preview).x > room)
            if (const char* remark = std::strstr(preview, " ("); remark != nullptr && remark != preview)
            {
                brief.resize(remark - preview);
                preview = brief.c_str();
            }
        const float size = Tiles::FitSize(ImGui::GetFont(), ImGui::GetFontSize(), 14.0f * Tiles::page.u, room, preview);
        const float height = ImGui::GetFrameHeight();
        ImGui::PushFont(ImGui::GetFont(), size);
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(ImGui::GetStyle().FramePadding.x, (height - ImGui::GetFontSize()) * 0.5f));
        // The list stands out from the blocks under it
        ImGui::PushStyleColor(ImGuiCol_PopupBg, ShellPal::PanelHi);
        ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(ShellPal::Green.x, ShellPal::Green.y, ShellPal::Green.z, 0.55f));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(14.0f * Tiles::page.u, 12.0f * Tiles::page.u));
        // A value with a colour of its own (the multiplier) tints its field
        const bool tinted = Tiles::page.tinted;
        const ImVec4 tint = Tiles::page.tint;
        Tiles::page.tinted = false;
        if (tinted)
            previewColour = &tint;
        // The screen ends for it where the menu does: a list that doesn't fit under its field opens over it
        ImVec2& screen = ImGui::GetMainViewport()->Size;
        const ImVec2 whole = screen;
        if (const ImGuiWindow* root = ImGui::GetCurrentWindow()->RootWindow; root != nullptr)
            screen.y = ImMin(screen.y, root->Pos.y + root->Size.y - ImGui::GetMainViewport()->Pos.y);
        const bool open = BeginCombo(Tiles::Bare(label).c_str(), preview, flags, previewColour, accent, accentColour);
        if (tinted)
            block.window()->DrawList->AddRect(block.control.Min, block.control.Max, ImGui::GetColorU32(tint), shellRound, 0, ImMax(2.0f * Tiles::page.u, 1.0f));
        screen = whole;
        ImGui::PopStyleVar();
        ImGui::PopStyleColor(2);
        // The style goes back before the list is drawn: these are the last two pushed
        ImGui::PopStyleVar();
        ImGui::PopFont();
        if (open)
        {
            // The names of the list in the letter of the value in its field
            block.End();
            ImGui::SetWindowFontScale(1.0f);
            ImGui::SetWindowFontScale(size / ImGui::GetFontSize());
        }
        return open;
    }

    ShellComboLimit(label);

    // The value inside its field: the field minus the arrow key and the padding on both sides
    std::string fittedPreview;
    if (preview != nullptr && (flags & (ImGuiComboFlags_NoPreview | ImGuiComboFlags_CustomPreview)) == 0)
    {
        const ImGuiStyle& fitStyle = ImGui::GetStyle();
        fittedPreview = FitText(preview, ImGui::CalcItemWidth() - ImGui::GetFrameHeight() - fitStyle.FramePadding.x * 2.0f);
        preview = fittedPreview.c_str();
    }

    const bool accented = accent != nullptr && accentColour != nullptr && preview != nullptr && std::strstr(preview, accent);

    if (!industrial)
    {
        if (accented && (flags & ImGuiComboFlags_CustomPreview) == 0)
        {
            const bool open = ImGui::BeginCombo(label, "", flags | ImGuiComboFlags_CustomPreview);

            if (ImGui::BeginComboPreview())
            {
                const ImU32 base = ImGui::GetColorU32(previewColour != nullptr ? *previewColour : ImGui::GetStyleColorVec4(ImGuiCol_Text));
                AddTextAccent(ImGui::GetWindowDrawList(), ImGui::GetCursorScreenPos(), base, preview, accent,
                              ImGui::GetColorU32(*accentColour));
                ImGui::EndComboPreview();
            }

            return open;
        }

        if (previewColour == nullptr || preview == nullptr)
            return ImGui::BeginCombo(label, preview, flags);

        const bool open = ImGui::BeginCombo(label, "", flags | ImGuiComboFlags_CustomPreview);

        if (ImGui::BeginComboPreview())
        {
            ImGui::TextColored(*previewColour, "%s", preview);
            ImGui::EndComboPreview();
        }

        return open;
    }

    ImGuiWindow* window = ImGui::GetCurrentWindow();

    // Variants without the field or the button keep the stock parts, in the colours of the theme
    if (window->SkipItems || flags != 0 || preview == nullptr)
    {
        const bool green = skin == Skin::Industrial;
        ImGui::PushStyleColor(ImGuiCol_Button, Design() ? ShellPal::Field : shell ? ShellMix(ShellPal::Panel, ShellPal::Green, 0.10f) : green ? ImVec4(0.10f, 0.42f, 0.08f, 1.0f) : OliveDim);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, shell ? ShellMix(ShellPal::Panel, ShellPal::Green, 0.22f) : green ? ImVec4(0.14f, 0.60f, 0.10f, 1.0f) : Olive);
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, shell ? ShellMix(ShellPal::Panel, ShellPal::Green, 0.30f) : green ? LampGreenDim : OliveLit);

        const bool open = ImGui::BeginCombo(label, preview, flags);

        ImGui::PopStyleColor(3);
        return open;
    }

    const ImGuiContext& g = *GImGui;
    const ImGuiStyle& style = g.Style;
    const ImGuiID id = window->GetID(label);
    const bool hovered = g.HoveredIdPreviousFrame == id;

    const float height = ImGui::GetFrameHeight();
    const float width = ImGui::CalcItemWidth();
    const ImVec2 min = window->DC.CursorPos;
    const ImVec2 fieldMax(min.x + width - height, min.y + height);

    // The new designs: field and arrow in one piece
    DrawWell(window->DrawList, min, Design() ? ImVec2(min.x + width, min.y + height) : fieldMax, hovered);

    window->DrawList->PushClipRect(ImVec2(min.x + 2.0f, min.y), ImVec2(fieldMax.x - 2.0f, fieldMax.y), true);
    AddTextAccent(window->DrawList, ImVec2(White() ? ImMax(min.x + 4.0f, fieldMax.x - ImGui::CalcTextSize(preview).x - 6.0f) : min.x + style.FramePadding.x, min.y + style.FramePadding.y),
                  ImGui::GetColorU32(previewColour != nullptr ? *previewColour : shell ? ShellPal::Text : LampGreen), preview,
                  accented ? accent : nullptr, accented ? ImGui::GetColorU32(*accentColour) : 0);
    window->DrawList->PopClipRect();

    if (!Design())
        DrawKey(window->DrawList, ImRect(ImVec2(fieldMax.x, min.y), ImVec2(min.x + width, min.y + height)),
            skin != Skin::Industrial            ? (hovered ? Olive : OliveDim)
            : hovered ? ImVec4(0.14f, 0.55f, 0.10f, 1.0f) : ImVec4(0.10f, 0.40f, 0.08f, 1.0f),
            hovered, false);

    const ImVec4 none(0.0f, 0.0f, 0.0f, 0.0f);

    for (const ImGuiCol color : { ImGuiCol_FrameBg, ImGuiCol_FrameBgHovered, ImGuiCol_FrameBgActive, ImGuiCol_Button,
                                  ImGuiCol_ButtonHovered, ImGuiCol_ButtonActive })
        ImGui::PushStyleColor(color, none);

    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 0.0f);

    const bool open = ImGui::BeginCombo(label, "", flags);

    ImGui::PopStyleVar();
    ImGui::PopStyleColor(6);

    // New interface: a name cut by the field is shown whole when the pointer is over it
    if (shell && !open && ImGui::IsItemHovered() && ImGui::CalcTextSize(preview).x > width - height - style.FramePadding.x * 2.0f)
        ImGui::SetTooltip("%s", preview);

    return open;
}

// ImGui::Combo, a block of its own in the pages of the new designs
inline bool Combo(const char* label, int* value, const char* const* items, int count)
{
    if (!Tiles::On())
        return ImGui::Combo(label, value, items, count);

    bool changed = false;
    if (BeginCombo(label, *value >= 0 && *value < count ? items[*value] : ""))
    {
        for (int i = 0; i < count; i++)
            if (ImGui::Selectable(items[i], i == *value) && i != *value)
            {
                *value = i;
                changed = true;
            }
        ImGui::EndCombo();
    }
    return changed;
}

// One of several options of which one is chosen: a lamp without a plate, lit on the chosen one. Same arguments,
// id and result as ImGui::RadioButton.
inline bool RadioButton(const char* label, bool chosen)
{
    if (Tiles::On())
        return false; // the pages that need one draw its options as parts of one field

    if (!industrial)
        return ImGui::RadioButton(label, chosen);

    ImGuiWindow* window = ImGui::GetCurrentWindow();

    if (window->SkipItems)
        return false;

    const ImGuiStyle& style = ImGui::GetStyle();
    const ImGuiID id = window->GetID(label);
    const ImVec2 labelSize = ImGui::CalcTextSize(label, nullptr, true);

    const float height = ImGui::GetFrameHeight();
    const ImVec2 pos = window->DC.CursorPos;
    const ImRect bounds(pos, ImVec2(pos.x + height + (labelSize.x > 0.0f ? style.ItemInnerSpacing.x + labelSize.x : 0.0f),
                                    pos.y + labelSize.y + style.FramePadding.y * 2.0f));

    ImGui::ItemSize(bounds, style.FramePadding.y);

    if (!ImGui::ItemAdd(bounds, id))
        return false;

    bool hovered = false, held = false;
    const bool pressed = ImGui::ButtonBehavior(bounds, id, &hovered, &held);

    if (pressed)
        ImGui::MarkItemEdited(id);

    ImGui::RenderNavCursor(bounds, id);

    DrawLamp(window->DrawList, ImVec2(ImFloor(pos.x + height * 0.5f), ImFloor(pos.y + height * 0.5f)),
             ImFloor(height * 0.5f) - 2.0f, chosen, hovered, held, Lamp::Amber);

    if (labelSize.x > 0.0f)
        ImGui::RenderText(ImVec2(pos.x + height + style.ItemInnerSpacing.x, pos.y + style.FramePadding.y), label);

    return pressed;
}

inline bool RadioButton(const char* label, int* value, int option)
{
    const bool pressed = RadioButton(label, *value == option);

    if (pressed)
        *value = option;

    return pressed;
}

// A section that folds: its header is a key across the panel. ImGui's header does the work, with its own
// background made invisible over the key.
inline bool CollapsingHeader(const char* label, ImGuiTreeNodeFlags flags = 0)
{
    if (Tiles::On())
        return Tiles::page.open;

    if (!industrial)
        return ImGui::CollapsingHeader(label, flags);

    ImGuiWindow* window = ImGui::GetCurrentWindow();

    if (!window->SkipItems)
    {
        const ImGuiContext& g = *GImGui;
        const ImGuiID id = window->GetID(label);
        const bool hovered = g.HoveredIdPreviousFrame == id;
        // New interface: the key stays inside its container, its whole edge in view
        const float extend = shell ? 0.0f : IM_TRUNC(window->WindowPadding.x * 0.5f);
        const float height = g.FontSize + g.Style.FramePadding.y * 2.0f;

        DrawKey(window->DrawList,
                ImRect(ImVec2(window->WorkRect.Min.x - extend, window->DC.CursorPos.y),
                       ImVec2(window->WorkRect.Max.x + extend, window->DC.CursorPos.y + height)),
                hovered ? Olive : OliveDim, hovered, g.ActiveId == id);
    }

    const ImVec4 none(0.0f, 0.0f, 0.0f, 0.0f);

    ImGui::PushStyleColor(ImGuiCol_Header, none);
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, none);
    ImGui::PushStyleColor(ImGuiCol_HeaderActive, none);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 0.0f);

    const bool open = ImGui::CollapsingHeader(label, flags);

    ImGui::PopStyleVar();
    ImGui::PopStyleColor(3);

    // New interface: a little room under the key, so its lit edge isn't cut by the box that holds it
    if (shell)
        ImGui::Dummy(ImVec2(0.0f, 2.0f));

    return open;
}

// Name of a part of a panel: an engraved tag with a metal rule running from it to the edge. Takes the place of
// ImGui::SeparatorText, tooltips attach to it the same way.
inline void SectionPlate(const char* text)
{
    if (!industrial)
    {
        ImGui::SeparatorText(text);
        return;
    }

    ImGuiWindow* window = ImGui::GetCurrentWindow();

    if (window->SkipItems)
        return;

    const ImGuiStyle& style = ImGui::GetStyle();
    const char* textEnd = ImGui::FindRenderedTextEnd(text);
    const ImVec2 textSize = ImGui::CalcTextSize(text, textEnd);

    ImGui::Dummy(ImVec2(0.0f, ImFloor(style.ItemSpacing.y * 0.5f)));

    // New interface: the name in capitals in the secondary colour and a thin rule to the edge
    if (shell)
    {
        const std::string name = Upper(text);
        ImGui::PushStyleColor(ImGuiCol_Text, ShellPal::Text2);
        ImGui::TextUnformatted(name.c_str());
        ImGui::PopStyleColor();
        const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
        const float y = ImFloor((a.y + b.y) * 0.5f);
        if (!Design() && b.x + 10.0f < window->WorkRect.Max.x)
            window->DrawList->AddLine(ImVec2(b.x + 10.0f, y), ImVec2(window->WorkRect.Max.x, y), ImGui::GetColorU32(ShellPal::Line));
        return;
    }

    const ImVec2 pos = window->DC.CursorPos;
    const float pad = style.FramePadding.x + 2.0f;
    const float height = textSize.y + 6.0f;
    const ImVec2 tagMax(pos.x + textSize.x + pad * 2.0f, pos.y + height);
    const float right = window->WorkRect.Max.x;

    ImDrawList* draw = window->DrawList;

    // Fallout 2: the name in inverse video (dark letters on a phosphor block) and a double rule to the edge
    if (skin == Skin::Crt)
    {
        const std::string name = Upper(text);
        const ImVec2 nameSize = TitleTextSize(name.c_str());
        const ImVec2 blockMax(pos.x + nameSize.x + pad * 2.0f, pos.y + height);
        const float y = ImFloor(pos.y + height * 0.5f);

        draw->AddRectFilled(pos, blockMax, ImGui::GetColorU32(Alpha(LampGreen, 0.88f)));
        AddTitleText(draw, ImVec2(pos.x + pad, pos.y + 3.0f), ImGui::GetColorU32(GraphiteDeep), name.c_str());

        if (right > blockMax.x + 6.0f)
        {
            draw->AddLine(ImVec2(blockMax.x + 6.0f, y - 1.0f), ImVec2(right, y - 1.0f), ImGui::GetColorU32(Alpha(TrimGold, 0.85f)));
            draw->AddLine(ImVec2(blockMax.x + 6.0f, y + 2.0f), ImVec2(right, y + 2.0f), ImGui::GetColorU32(Alpha(TrimTitanium, 0.75f)));
        }

        ImGui::Dummy(ImVec2(ImMax(1.0f, right - pos.x), height));
        return;
    }

    // Terminal: "> NAME" in amber and a dashed line; Flat: the name in the title colour over a thin line
    if (skin != Skin::Industrial)
    {
        const bool terminal = TerminalLike();
        const std::string name = terminal ? "> " + Upper(text) : std::string(text, textEnd);
        const ImVec2 nameSize = ImGui::CalcTextSize(name.c_str());
        const float y = ImFloor(pos.y + height * 0.5f);

        draw->AddText(ImVec2(pos.x, pos.y + 3.0f), ImGui::GetColorU32(TextTitle), name.c_str());

        if (terminal)
        {
            for (float x = pos.x + nameSize.x + 8.0f; x < right; x += 6.0f)
                draw->AddLine(ImVec2(x, y), ImVec2(ImMin(x + 3.0f, right), y), ImGui::GetColorU32(Alpha(TrimGold, 0.85f)));
        }
        else if (right > pos.x + nameSize.x + 8.0f)
        {
            draw->AddLine(ImVec2(pos.x + nameSize.x + 8.0f, y), ImVec2(right, y), ImGui::GetColorU32(Metal));
        }

        ImGui::Dummy(ImVec2(ImMax(1.0f, right - pos.x), height));
        return;
    }

    // Tag: a small raised plate
    draw->AddRectFilledMultiColor(pos, tagMax, ImGui::GetColorU32(Shade(Olive, 1.10f)), ImGui::GetColorU32(Shade(Olive, 1.10f)),
                                  ImGui::GetColorU32(OliveDim), ImGui::GetColorU32(OliveDim));
    draw->AddRect(pos, tagMax, ImGui::GetColorU32(Shadow));
    draw->AddLine(ImVec2(pos.x + 1.0f, pos.y + 1.0f), ImVec2(tagMax.x - 2.0f, pos.y + 1.0f),
                  ImGui::GetColorU32(Alpha(MetalLight, 0.50f)));
    draw->AddText(ImVec2(pos.x + pad, pos.y + 3.0f), ImGui::GetColorU32(TitleAmber), text, textEnd);

    // Rule: a groove in the panel
    const float y = ImFloor(pos.y + height * 0.5f);

    if (right > tagMax.x + 4.0f)
    {
        draw->AddLine(ImVec2(tagMax.x + 4.0f, y), ImVec2(right, y), ImGui::GetColorU32(Shadow));
        draw->AddLine(ImVec2(tagMax.x + 4.0f, y + 1.0f), ImVec2(right, y + 1.0f), ImGui::GetColorU32(Alpha(Metal, 0.85f)));
    }

    ImGui::Dummy(ImVec2(ImMax(1.0f, right - pos.x), height));
}

// --- Worn metal ----------------------------------------------------------------------------------------------
// A small tile of grain, brushing, stains and scratches made here from numbers, no image file. It is laid over
// plates with little opacity: lighter and darker than the paint under it, never a colour of its own. The renderer
// of the menu makes the texture from these pixels the way it does with the font.

inline ImTextureData* metalTile = nullptr;
inline constexpr int MetalTileSize = 128;

inline unsigned MetalHash(unsigned x, unsigned y, unsigned seed)
{
    unsigned h = x * 374761393u + y * 668265263u + seed * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}

// Smooth noise that repeats every `period` pixels, so the tile has no seams. -1 to 1.
inline float MetalNoise(float x, float y, int cell, int period, unsigned seed)
{
    const int cells = period / cell;
    const float fx = x / cell, fy = y / cell;
    const int x0 = (int) fx, y0 = (int) fy;
    const float tx = fx - x0, ty = fy - y0;
    const float sx = tx * tx * (3.0f - 2.0f * tx), sy = ty * ty * (3.0f - 2.0f * ty);

    const auto value = [&](int cx, int cy)
    { return (MetalHash((unsigned) (cx % cells), (unsigned) (cy % cells), seed) & 0xFFFF) / 32767.5f - 1.0f; };

    const float top = value(x0, y0) + (value(x0 + 1, y0) - value(x0, y0)) * sx;
    const float bottom = value(x0, y0 + 1) + (value(x0 + 1, y0 + 1) - value(x0, y0 + 1)) * sx;

    return top + (bottom - top) * sy;
}

inline void FillMetalTile(unsigned char* pixels)
{
    const int size = MetalTileSize;

    for (int y = 0; y < size; y++)
    {
        for (int x = 0; x < size; x++)
        {
            // Grain of the paint, brushing along the plate, and stains of wear
            float v = ((MetalHash((unsigned) x, (unsigned) y, 1) & 0xFF) / 127.5f - 1.0f) * 7.0f;

            {
                const float t = (x % 32) / 32.0f, s = t * t * (3.0f - 2.0f * t);
                const float a = (MetalHash((unsigned) (x / 32 % 4), (unsigned) y, 2) & 0xFFFF) / 32767.5f - 1.0f;
                const float b = (MetalHash((unsigned) ((x / 32 + 1) % 4), (unsigned) y, 2) & 0xFFFF) / 32767.5f - 1.0f;

                v += (a + (b - a) * s) * 9.0f;
            }
            v += MetalNoise((float) x, (float) y, 32, size, 3) * 16.0f;
            v += MetalNoise((float) x, (float) y, 8, size, 4) * 6.0f;

            unsigned char* p = pixels + (y * size + x) * 4;

            p[0] = p[1] = p[2] = v > 0.0f ? 255 : 0;
            p[3] = (unsigned char) ImClamp(ImAbs(v) * 5.0f, 0.0f, 255.0f);
        }
    }

    // A few fine scratches down to the bare metal, at a slight slant, wrapping around the tile
    for (int s = 0; s < 4; s++)
    {
        const unsigned h = MetalHash((unsigned) s, 17u, 5);
        const int length = 18 + (int) (h % 46);
        const float slope = ((int) ((h >> 8) % 9) - 4) / 14.0f;
        int x = (int) ((h >> 12) % size);
        float y = (float) ((h >> 20) % size);

        for (int i = 0; i < length; i++)
        {
            unsigned char* p = pixels + ((((int) y) % size + size) % size * size + (x + i) % size) * 4;
            const float fade = 1.0f - ImAbs(i - length * 0.5f) / (length * 0.5f);

            p[0] = p[1] = p[2] = 255;
            p[3] = (unsigned char) ImMax((float) p[3], 110.0f * fade);
            y += slope;
        }
    }
}

// Keeps the tile alive in the menu being drawn and tells whether it can be used in this frame
inline bool MetalTileReady()
{
    ImGuiContext* context = ImGui::GetCurrentContext();

    if (context == nullptr || (context->IO.BackendFlags & ImGuiBackendFlags_RendererHasTextures) == 0)
        return false;

    if (metalTile == nullptr)
    {
        metalTile = IM_NEW(ImTextureData)();
        metalTile->Create(ImTextureFormat_RGBA32, MetalTileSize, MetalTileSize);
        metalTile->UseColors = true;
        metalTile->RefCount = 1;
        metalTile->UsedRect = { 0, 0, (unsigned short) MetalTileSize, (unsigned short) MetalTileSize };
        FillMetalTile(metalTile->Pixels);
        metalTile->SetStatus(ImTextureStatus_WantCreate);
    }

    if (!context->UserTextures.contains(metalTile))
        ImGui::RegisterUserTexture(metalTile);

    // The renderer rebuilt its objects and dropped it, the pixels are still here
    if (metalTile->Status == ImTextureStatus_Destroyed)
        metalTile->SetStatus(ImTextureStatus_WantCreate);

    return metalTile->GetTexID() != ImTextureID_Invalid;
}

// Lays the worn metal over a rectangle, tile next to tile
inline void DrawMetal(ImDrawList* draw, const ImVec2& min, const ImVec2& max, float opacity)
{
    if (skin != Skin::Industrial || !MetalTileReady() || max.x <= min.x || max.y <= min.y)
        return;

    const ImU32 tint = ImGui::GetColorU32(ImVec4(1.0f, 1.0f, 1.0f, opacity * metalOpacity));
    const float size = (float) MetalTileSize;

    // Tiles are counted from a fixed grid, the wear doesn't slide when a panel moves by a few pixels
    const float startX = ImFloor(min.x / size) * size;
    const float startY = ImFloor(min.y / size) * size;

    for (float y = startY; y < max.y; y += size)
    {
        for (float x = startX; x < max.x; x += size)
        {
            const ImVec2 a(ImMax(x, min.x), ImMax(y, min.y));
            const ImVec2 b(ImMin(x + size, max.x), ImMin(y + size, max.y));

            draw->AddImage(metalTile->GetTexRef(), a, b, ImVec2((a.x - x) / size, (a.y - y) / size),
                           ImVec2((b.x - x) / size, (b.y - y) / size), tint);
        }
    }
}

// --- Chassis and plates --------------------------------------------------------------------------------------
// Compact technical panel: a dark chassis with rounded corners and a thick rim, a fine line of yellow trim running
// inside it, warning stripes on the top bar, and every module a dark plate framed in the same trim with its
// corners cut off. All of it is drawing behind what the window holds; nothing here takes a click.
// Yellow is for what stands out; the secondary lines (the second line inside a plate, the joints of the chassis)
// are bare titanium, a neutral grey that reads on the dark steel without competing with the trim.


// Outline of a rectangle with its four corners cut off
inline void ChamferPoints(ImVec2 points[8], const ImVec2& min, const ImVec2& max, float cut)
{
    points[0] = ImVec2(min.x + cut, min.y);
    points[1] = ImVec2(max.x - cut, min.y);
    points[2] = ImVec2(max.x, min.y + cut);
    points[3] = ImVec2(max.x, max.y - cut);
    points[4] = ImVec2(max.x - cut, max.y);
    points[5] = ImVec2(min.x + cut, max.y);
    points[6] = ImVec2(min.x, max.y - cut);
    points[7] = ImVec2(min.x, min.y + cut);
}

inline void DrawChamferFrame(ImDrawList* draw, const ImVec2& min, const ImVec2& max, float cut, ImU32 color, float thickness = 1.0f)
{
    ImVec2 points[8];
    ChamferPoints(points, min, max, cut);
    draw->AddPolyline(points, 8, color, ImDrawFlags_Closed, thickness);
}

// Bracket of trim around one corner of a chamfered frame: the cut and a stretch of both edges, heavier than the
// line of the frame. cornerX/cornerY: -1 left or top, 1 right or bottom.
inline void DrawCornerBracket(ImDrawList* draw, const ImVec2& min, const ImVec2& max, float cut, float length, int cornerX,
                              int cornerY, ImU32 color)
{
    const float x = cornerX < 0 ? min.x : max.x, y = cornerY < 0 ? min.y : max.y;
    const float dx = (float) -cornerX, dy = (float) -cornerY;

    const ImVec2 points[4] = { ImVec2(x + dx * (cut + length), y), ImVec2(x + dx * cut, y), ImVec2(x, y + dy * cut),
                               ImVec2(x, y + dy * (cut + length)) };

    draw->AddPolyline(points, 4, color, ImDrawFlags_None, 2.0f);
}

// Slanted warning stripes inside a rectangle
inline void DrawStripes(ImDrawList* draw, const ImVec2& min, const ImVec2& max, const ImVec4& color, float width)
{
    if (max.x - min.x < width * 2.0f)
        return;

    const float height = max.y - min.y;
    const ImU32 paint = ImGui::GetColorU32(color);

    draw->PushClipRect(min, max, true);

    for (float x = min.x - height; x < max.x; x += width * 2.0f)
    {
        draw->AddQuadFilled(ImVec2(x + height, min.y), ImVec2(x + height + width, min.y), ImVec2(x + width, max.y),
                            ImVec2(x, max.y), paint);
    }

    draw->PopClipRect();
}

// A reinforcement plate in a corner of the chassis, with its screw. cornerX/cornerY say which way the corner of
// the chassis is from the plate (-1 left or up, 1 right or down).
inline void DrawCornerPlate(ImDrawList* draw, const ImVec2& corner, float size, int cornerX, int cornerY)
{
    if (skin != Skin::Industrial)
        return;

    const float cut = ImFloor(size * 0.38f);
    const float dx = (float) -cornerX, dy = (float) -cornerY;

    // Along both edges from just inside the round corner of the chassis, with the inner corner cut off
    const ImVec2 points[6] = { ImVec2(corner.x + dx * cut, corner.y),
                               ImVec2(corner.x + dx * size, corner.y),
                               ImVec2(corner.x + dx * size, corner.y + dy * (size - cut)),
                               ImVec2(corner.x + dx * (size - cut), corner.y + dy * size),
                               ImVec2(corner.x, corner.y + dy * size),
                               ImVec2(corner.x, corner.y + dy * cut) };

    draw->AddConvexPolyFilled(points, 6, ImGui::GetColorU32(Shade(MetalDark, 1.05f)));
    draw->AddPolyline(points, 6, ImGui::GetColorU32(Shadow), ImDrawFlags_Closed, 1.0f);
    draw->AddLine(points[cornerY < 0 ? 0 : 3], points[cornerY < 0 ? 1 : 4], ImGui::GetColorU32(Alpha(MetalLight, cornerY < 0 ? 0.50f : 0.25f)));

    DrawScrew(draw, ImVec2(ImFloor(corner.x + dx * size * 0.46f), ImFloor(corner.y + dy * size * 0.46f)),
              ImMax(2.0f, ImFloor(size * 0.15f)));
}

// What a window needs around its Begin to be drawn as a chassis: round corners, a wider margin for the rim to
// live in, and a taller title bar for the top bar of the machine. Popped right after Begin, so nothing inside the
// window is laid out with them.
inline void PushChassisStyle()
{
    const ImGuiStyle& style = ImGui::GetStyle();

    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding,
                        skin == Skin::Crt ? 12.0f : TerminalLike() ? 0.0f : skin == Skin::Flat ? 8.0f : ImFloor(style.WindowPadding.x * 1.25f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(ImFloor(style.WindowPadding.x * 1.5f), ImFloor(style.WindowPadding.y * 1.5f)));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(style.FramePadding.x, ImFloor(style.FramePadding.y * 3.6f)));
}

inline void PopChassisStyle() { ImGui::PopStyleVar(3); }

// The window being drawn as the chassis of the console. Its title bar becomes the top bar of the machine: the
// name on a recessed plate at the left, warning stripes after it. Needs the window to have been begun with
// ChassisRounding as its rounding and without a collapse or a close button, which would end up under the bar.
inline void DrawChassis()
{
    if (!industrial)
    {
        ImGuiWindow* window = ImGui::GetCurrentWindow();

        if (window->SkipItems || window->TitleBarHeight <= 0.0f)
            return;

        // Where ImGui writes the title: after the frame padding, centred in the bar's height
        const ImGuiStyle& style = ImGui::GetStyle();
        const char* nameEnd = ImGui::FindRenderedTextEnd(window->Name);
        const char* at = strstr(window->Name, "ILION");

        if (at == nullptr || at >= nameEnd)
            return;

        const ImRect bar = window->TitleBarRect();
        const float x = bar.Min.x + style.FramePadding.x + ImGui::CalcTextSize(window->Name, at).x;
        const float y = bar.Min.y + ImFloor((bar.GetHeight() - ImGui::GetFontSize()) * 0.5f);
        const ImVec4 background = ImGui::GetStyleColorVec4(ImGuiCol_TitleBgActive);

        window->DrawList->PushClipRect(bar.Min, bar.Max, false);
        window->DrawList->AddText(ImVec2(x, y), ImGui::GetColorU32(IlionYellow(background)), at, at + 5);
        window->DrawList->PopClipRect();
        return;
    }

    ImGuiWindow* window = ImGui::GetCurrentWindow();

    if (window->SkipItems)
        return;

    const ImGuiStyle& style = ImGui::GetStyle();
    const ImVec2 min = window->Pos;
    const ImVec2 max(window->Pos.x + window->Size.x, window->Pos.y + window->Size.y);
    const float rim = ImMax(4.0f, ImFloor(window->WindowPadding.x * 0.66f));
    const float rounding = window->WindowRounding;
    const float title = window->TitleBarHeight;

    ImDrawList* draw = window->DrawList;

    draw->PushClipRect(min, max, false);

    if (skin != Skin::Industrial)
    {
        const bool terminal = TerminalLike();
        const char* nameEnd = ImGui::FindRenderedTextEnd(window->Name);
        const ImVec2 nameSize = ImGui::CalcTextSize(window->Name, nameEnd);

        // Title bar painted over, the name drawn again in the skin's way
        if (title > 0.0f)
        {
            draw->AddRectFilled(ImVec2(min.x + 1.0f, min.y + 1.0f), ImVec2(max.x - 1.0f, min.y + title),
                                ImGui::GetColorU32(terminal ? GraphiteDeep : Graphite), terminal ? 0.0f : rounding,
                                ImDrawFlags_RoundCornersTop);

            const ImVec2 namePos(ImFloor(min.x + style.WindowPadding.x), ImFloor(min.y + (title - nameSize.y) * 0.5f));

            if (skin == Skin::Crt)
            {
                // Fallout 2: the name on an amber plate, dark letters, and a double phosphor rule under the bar
                const std::string name = Upper(window->Name);
                const ImVec2 size = TitleTextSize(name.c_str());
                const float pad = style.FramePadding.x + 2.0f;

                draw->AddRectFilled(ImVec2(namePos.x - pad, namePos.y - 2.0f), ImVec2(namePos.x + size.x + pad, namePos.y + size.y + 2.0f),
                                    ImGui::GetColorU32(Alpha(TitleAmber, 0.90f)));

                const size_t at = name.find("ILION");
                ImFont* titleFont = TitleFont() != nullptr ? TitleFont() : ImGui::GetFont();

                if (at != std::string::npos)
                {
                    const float start = namePos.x + TitleTextSize(name.c_str(), name.c_str() + at).x;
                    const float width = TitleTextSize(name.c_str() + at, name.c_str() + at + 5).x;
                    draw->AddRectFilled(ImVec2(start - 2.0f, namePos.y - 1.0f), ImVec2(start + width + 2.0f, namePos.y + size.y + 1.0f),
                                        ImGui::GetColorU32(GraphiteDeep));
                }

                AddWindowName(draw, titleFont, ImGui::GetFontSize(), namePos, ImGui::GetColorU32(GraphiteDeep),
                              ImGui::GetColorU32(IlionYellow(GraphiteDeep)), name.c_str());
                draw->AddLine(ImVec2(min.x + 8.0f, min.y + title - 3.0f), ImVec2(max.x - 8.0f, min.y + title - 3.0f),
                              ImGui::GetColorU32(Alpha(LampGreen, 0.70f)));
                draw->AddLine(ImVec2(min.x + 8.0f, min.y + title - 1.0f), ImVec2(max.x - 8.0f, min.y + title - 1.0f),
                              ImGui::GetColorU32(Alpha(LampGreen, 0.35f)));
            }
            else if (terminal)
            {
                const std::string name = Upper(window->Name);
                AddWindowName(draw, ImGui::GetFont(), ImGui::GetFontSize(), namePos, ImGui::GetColorU32(TitleAmber),
                              ImGui::GetColorU32(IlionYellow(GraphiteDeep)), name.c_str());

                // A cursor block after the name, and a double rule under the bar
                const float x = namePos.x + ImGui::CalcTextSize(name.c_str()).x + 6.0f;
                draw->AddRectFilled(ImVec2(x, namePos.y + 1.0f), ImVec2(x + ImFloor(nameSize.y * 0.5f), namePos.y + nameSize.y - 1.0f),
                                    ImGui::GetColorU32(TitleAmber));
                draw->AddLine(ImVec2(min.x + 2.0f, min.y + title - 3.0f), ImVec2(max.x - 2.0f, min.y + title - 3.0f),
                              ImGui::GetColorU32(Alpha(LampGreen, 0.85f)));
                draw->AddLine(ImVec2(min.x + 2.0f, min.y + title - 1.0f), ImVec2(max.x - 2.0f, min.y + title - 1.0f),
                              ImGui::GetColorU32(Alpha(LampGreen, 0.45f)));
            }
            else
            {
                AddWindowName(draw, ImGui::GetFont(), ImGui::GetFontSize(), namePos, ImGui::GetColorU32(TextTitle),
                              ImGui::GetColorU32(IlionYellow(Graphite)), window->Name, nameEnd);
                draw->AddLine(ImVec2(min.x + 1.0f, min.y + title - 1.0f), ImVec2(max.x - 1.0f, min.y + title - 1.0f),
                              ImGui::GetColorU32(Alpha(LampGreen, 0.65f)));
            }
        }

        if (terminal)
        {
            // Scanlines of a phosphor screen and a double frame
            const float step = skin == Skin::Crt ? 2.0f : 3.0f;

            for (float y = min.y + title; y < max.y; y += step)
                draw->AddLine(ImVec2(min.x + 2.0f, y), ImVec2(max.x - 2.0f, y), ImGui::GetColorU32(Alpha(Text, skin == Skin::Crt ? 0.035f : 0.025f)));

            draw->AddRect(ImVec2(min.x + 1.0f, min.y + 1.0f), ImVec2(max.x - 1.0f, max.y - 1.0f), ImGui::GetColorU32(Alpha(TrimGold, 0.95f)),
                          skin == Skin::Crt ? rounding : 0.0f);
            draw->AddRect(ImVec2(min.x + 4.0f, min.y + 4.0f), ImVec2(max.x - 4.0f, max.y - 4.0f), ImGui::GetColorU32(Alpha(TrimTitanium, 0.80f)),
                          skin == Skin::Crt ? ImMax(0.0f, rounding - 3.0f) : 0.0f);

            if (skin == Skin::Crt)
            {
                // The bezel of the set: a band of aged amber plastic round the glass
                draw->AddRect(ImVec2(min.x + 1.5f, min.y + 1.5f), ImVec2(max.x - 1.5f, max.y - 1.5f),
                              ImGui::GetColorU32(Alpha(Shade(TitleAmber, 0.45f), 0.95f)), rounding, 0, 3.0f);
                draw->AddRect(ImVec2(min.x + 0.5f, min.y + 0.5f), ImVec2(max.x - 0.5f, max.y - 0.5f),
                              ImGui::GetColorU32(Alpha(TitleAmber, 0.55f)), rounding, 0, 1.0f);

                const float width = max.x - min.x, height = max.y - min.y;
                const float band = ImMin(width, height) * 0.12f;
                const ImU32 dark = ImGui::GetColorU32(ImVec4(0.0f, 0.0f, 0.0f, 0.42f));
                const ImU32 clear = ImGui::GetColorU32(ImVec4(0.0f, 0.0f, 0.0f, 0.0f));

                // The tube darkens towards its edges: the depth of curved glass
                draw->AddRectFilledMultiColor(ImVec2(min.x, min.y + title), ImVec2(max.x, min.y + title + band), dark, dark, clear, clear);
                draw->AddRectFilledMultiColor(ImVec2(min.x, max.y - band), max, clear, clear, dark, dark);
                draw->AddRectFilledMultiColor(ImVec2(min.x, min.y + title), ImVec2(min.x + band, max.y), dark, clear, clear, dark);
                draw->AddRectFilledMultiColor(ImVec2(max.x - band, min.y + title), max, clear, dark, dark, clear);

                // A soft reflection across the upper part of the glass, and the diffuse light of the phosphor
                const ImU32 shine = ImGui::GetColorU32(ImVec4(0.75f, 1.0f, 0.70f, 0.045f));
                draw->AddRectFilledMultiColor(ImVec2(min.x + band, min.y + title), ImVec2(max.x - band, min.y + title + height * 0.20f), shine, shine,
                                              clear, clear);
                draw->AddRect(ImVec2(min.x + 6.0f, min.y + title + 2.0f), ImVec2(max.x - 6.0f, max.y - 6.0f),
                              ImGui::GetColorU32(Alpha(Text, 0.05f)), ImMax(0.0f, rounding - 4.0f), 0, 6.0f);

                // Worn phosphor: faint specks, always in the same places
                for (unsigned i = 0; i < 180; i++)
                {
                    const unsigned h = MetalHash(i, 31u, 7u);
                    const float x = min.x + band * 0.5f + (float) (h % 1000u) / 1000.0f * (width - band);
                    const float y = min.y + title + (float) ((h >> 10) % 1000u) / 1000.0f * (height - title - band * 0.5f);
                    draw->AddRectFilled(ImVec2(x, y), ImVec2(x + 1.0f, y + 1.0f), ImGui::GetColorU32(Alpha(Text, 0.05f + (float) ((h >> 22) & 7u) * 0.01f)));
                }
            }
        }
        else
        {
            draw->AddRect(min, max, ImGui::GetColorU32(Metal), rounding);
        }

        draw->PopClipRect();
        return;
    }

    // Paint of the cabinet
    DrawMetal(draw, ImVec2(min.x + rim, min.y + title), ImVec2(max.x - rim, max.y - rim), 0.10f);

    // Top bar
    if (title > 0.0f)
    {
        const ImVec2 barMin(min.x + rim, min.y + rim * 0.5f), barMax(max.x - rim, min.y + title);

        draw->AddRectFilledMultiColor(ImVec2(min.x + 2.0f, min.y + 2.0f), ImVec2(max.x - 2.0f, barMax.y),
                                      ImGui::GetColorU32(Shade(Graphite, 1.35f)), ImGui::GetColorU32(Shade(Graphite, 1.35f)),
                                      ImGui::GetColorU32(GraphiteDeep), ImGui::GetColorU32(GraphiteDeep));
        DrawMetal(draw, ImVec2(min.x + 2.0f, min.y + 2.0f), ImVec2(max.x - 2.0f, barMax.y), 0.22f);

        // What is left of the bar between the rim above and the joint below is where its parts go
        const float bandTop = min.y + rim + 2.0f, bandBottom = barMax.y - 3.0f;
        const float bandHeight = bandBottom - bandTop;

        // Name plate: a raised plate of dark steel with a line of trim, the name engraved on it a little
        // larger than the text of the menu, as far as the bar has room for
        const char* nameEnd = ImGui::FindRenderedTextEnd(window->Name);
        ImFont* font = ImGui::GetFont();
        const float fontSize = ImFloor(ImMin(ImGui::GetFontSize() * 1.12f, bandHeight - 6.0f));
        const ImVec2 nameSize = font->CalcTextSizeA(fontSize, FLT_MAX, 0.0f, window->Name, nameEnd);
        const float platePad = ImFloor(style.FramePadding.x * 3.0f);
        const float plateHeight = ImMin(bandHeight, nameSize.y + 8.0f);
        const float plateLeft = ImFloor(min.x + rim * 3.0f + rim);
        const float plateTop = ImFloor(bandTop + (bandHeight - plateHeight) * 0.5f);
        const ImVec2 plateMin(plateLeft, plateTop), plateMax(plateLeft + nameSize.x + platePad * 2.0f, plateTop + plateHeight);

        if (fontSize >= 8.0f && plateMax.x < barMax.x - rim * 4.0f)
        {
            draw->AddRectFilled(ImVec2(plateMin.x - 1.0f, plateMin.y - 1.0f), ImVec2(plateMax.x + 1.0f, plateMax.y + 2.0f),
                                ImGui::GetColorU32(Shadow), 2.0f);
            draw->AddRectFilledMultiColor(plateMin, plateMax, ImGui::GetColorU32(Shade(Olive, 0.95f)), ImGui::GetColorU32(Shade(Olive, 0.95f)),
                                          ImGui::GetColorU32(Shade(OliveDim, 0.70f)), ImGui::GetColorU32(Shade(OliveDim, 0.70f)));
            DrawMetal(draw, plateMin, plateMax, 0.18f);
            draw->AddRect(plateMin, plateMax, ImGui::GetColorU32(Alpha(TrimGold, 0.75f)));
            draw->AddLine(ImVec2(plateMin.x + 1.0f, plateMin.y + 1.0f), ImVec2(plateMax.x - 2.0f, plateMin.y + 1.0f),
                          ImGui::GetColorU32(Alpha(MetalLight, 0.45f)));
            draw->AddLine(ImVec2(plateMin.x + 1.0f, plateMax.y - 2.0f), ImVec2(plateMax.x - 1.0f, plateMax.y - 2.0f),
                          ImGui::GetColorU32(Alpha(Shadow, 0.70f)));

            // Engraved: the shade of the cut below and to the right of every letter
            const ImVec2 textPos(ImFloor(plateMin.x + platePad), ImFloor(plateMin.y + (plateHeight - nameSize.y) * 0.5f));

            draw->AddText(font, fontSize, ImVec2(textPos.x + 1.0f, textPos.y + 1.0f), ImGui::GetColorU32(Alpha(Shadow, 0.90f)), window->Name,
                          nameEnd);
            AddWindowName(draw, font, fontSize, textPos, ImGui::GetColorU32(ImVec4(0.96f, 0.95f, 0.86f, 1.0f)),
                          ImGui::GetColorU32(IlionYellow(Olive)), window->Name, nameEnd);
        }

        // Warning stripes: a worn grey stretch after the name, a yellow one towards the right end
        const float stripe = ImMax(3.0f, ImFloor(title * 0.16f));
        const float stripesTop = ImFloor(bandTop + bandHeight * 0.22f), stripesBottom = ImFloor(bandBottom - bandHeight * 0.22f);
        const float free = barMax.x - rim * 4.0f - plateMax.x;

        if (free > title * 5.0f)
        {
            const float greyLeft = plateMax.x + title * 0.6f;
            const float yellowRight = barMax.x - rim * 4.0f;

            DrawStripes(draw, ImVec2(greyLeft, stripesTop), ImVec2(greyLeft + ImMin(free * 0.22f, title * 3.0f), stripesBottom),
                        Alpha(Metal, 0.55f), stripe);
            DrawStripes(draw, ImVec2(yellowRight - ImMin(free * 0.30f, title * 4.5f), stripesTop), ImVec2(yellowRight, stripesBottom),
                        Alpha(StripeYellow, 0.85f), stripe);
        }

        // Where the top bar meets the cabinet
        draw->AddLine(ImVec2(barMin.x, barMax.y - 1.0f), ImVec2(barMax.x, barMax.y - 1.0f), ImGui::GetColorU32(Shadow));
        draw->AddLine(ImVec2(barMin.x, barMax.y), ImVec2(barMax.x, barMax.y), ImGui::GetColorU32(Alpha(TrimTitanium, 0.55f)));
    }

    // Rim: a thick band of dark steel following the round corners, lit along its upper and left sides
    const float half = rim * 0.5f;

    draw->AddRect(ImVec2(min.x + half, min.y + half), ImVec2(max.x - half, max.y - half), ImGui::GetColorU32(Shade(MetalDark, 1.18f)),
                  rounding, ImDrawFlags_None, rim);

    // Its inner half falls away from the light: the ridge of a bevel
    draw->AddRect(ImVec2(min.x + rim * 0.75f, min.y + rim * 0.75f), ImVec2(max.x - rim * 0.75f, max.y - rim * 0.75f),
                  ImGui::GetColorU32(Shade(MetalDark, 0.78f)), ImMax(0.0f, rounding - rim * 0.5f), ImDrawFlags_None, rim * 0.5f);
    draw->AddRect(min, max, ImGui::GetColorU32(Shadow), rounding, ImDrawFlags_None, 1.5f);
    draw->AddRect(ImVec2(min.x + 1.0f, min.y + 1.0f), ImVec2(max.x - 1.0f, max.y - 1.0f), ImGui::GetColorU32(Alpha(MetalLight, 0.22f)),
                  ImMax(0.0f, rounding - 1.0f));
    draw->AddLine(ImVec2(min.x + rounding, min.y + 1.0f), ImVec2(max.x - rounding, min.y + 1.0f), ImGui::GetColorU32(Alpha(MetalLight, 0.65f)));
    draw->AddLine(ImVec2(min.x + 1.0f, min.y + rounding), ImVec2(min.x + 1.0f, max.y - rounding), ImGui::GetColorU32(Alpha(MetalLight, 0.40f)));
    draw->AddLine(ImVec2(min.x + rounding, max.y - 2.0f), ImVec2(max.x - rounding, max.y - 2.0f), ImGui::GetColorU32(Alpha(Shadow, 0.85f)));

    // Trim: the fine yellow line inside the rim, with a dark seam on its outer side
    const float trimRounding = ImMax(0.0f, rounding - rim);

    draw->AddRect(ImVec2(min.x + rim - 1.0f, min.y + rim - 1.0f), ImVec2(max.x - rim + 1.0f, max.y - rim + 1.0f),
                  ImGui::GetColorU32(Shadow), trimRounding + 1.0f);
    draw->AddRect(ImVec2(min.x + rim, min.y + rim), ImVec2(max.x - rim, max.y - rim), ImGui::GetColorU32(Alpha(TrimGold, 0.70f)),
                  trimRounding);

    // Corner plates. The upper ones are as high as the top bar lets them, the lower ones stay inside the margin
    // so they never sit under a control.
    const float upperPlate = title > 0.0f ? ImMin(ImFloor(rim * 3.0f), title - 2.0f) : window->WindowPadding.x;
    const float lowerPlate = window->WindowPadding.x + 1.0f;

    DrawCornerPlate(draw, min, upperPlate, -1, -1);
    DrawCornerPlate(draw, ImVec2(max.x, min.y), upperPlate, 1, -1);
    DrawCornerPlate(draw, ImVec2(min.x, max.y), lowerPlate, -1, 1);
    DrawCornerPlate(draw, max, lowerPlate, 1, 1);

    draw->PopClipRect();
}

// A joint across the chassis at the height where drawing is now: the line where the bottom band of the menu
// meets the rest of the cabinet.
inline void DrawChassisJoint()
{
    if (!industrial)
        return;

    ImGuiWindow* window = ImGui::GetCurrentWindow();
    const ImGuiStyle& style = ImGui::GetStyle();
    const float rim = ImMax(4.0f, ImFloor(window->WindowPadding.x * 0.66f));
    const float y = ImFloor(window->DC.CursorPos.y - style.ItemSpacing.y * 0.5f) - 1.0f;
    const float left = window->Pos.x + rim + 1.0f, right = window->Pos.x + window->Size.x - rim - 1.0f;

    window->DrawList->PushClipRect(window->Pos, ImVec2(window->Pos.x + window->Size.x, window->Pos.y + window->Size.y), false);

    if (skin == Skin::Industrial)
    {
        window->DrawList->AddLine(ImVec2(left, y), ImVec2(right, y), ImGui::GetColorU32(Shadow));
        window->DrawList->AddLine(ImVec2(left, y + 1.0f), ImVec2(right, y + 1.0f), ImGui::GetColorU32(Alpha(TrimTitanium, 0.45f)));
    }
    else
    {
        window->DrawList->AddLine(ImVec2(left, y), ImVec2(right, y), ImGui::GetColorU32(TerminalLike() ? Alpha(TrimGold, 0.85f) : MetalDark));
    }

    window->DrawList->PopClipRect();
}

// How much of the corners of a module plate is cut off
inline float CardCut() { return ImFloor(ImGui::GetStyle().WindowPadding.x * 0.75f); }

// Body of a card: a module plate set into the chassis. Dark steel with its corners cut off, a seat around it,
// a frame of yellow trim with a second fainter line of titanium inside it, and a heavier bracket of trim at every
// corner.
inline void DrawCardBody(ImDrawList* draw, const ImVec2& min, const ImVec2& max)
{
    // New interface: the compact panel with a fine edge
    if (Design())
    {
        draw->AddRectFilled(min, max, ImGui::GetColorU32(ShellPal::Panel), shellCardRound);
        return;
    }

    if (shell)
    {
        draw->AddRectFilled(min, max, ImGui::GetColorU32(ShellPal::Panel), 4.0f);
        draw->AddRect(min, max, ImGui::GetColorU32(ShellPal::Line), 4.0f);
        return;
    }

    // Fallout 2: a plate with cut corners framed by a double line, an amber notch at two corners
    if (skin == Skin::Crt)
    {
        const float cut = ImMin(8.0f, ImMin(max.x - min.x, max.y - min.y) * 0.2f);
        ImVec2 points[8];

        ChamferPoints(points, min, max, cut);
        draw->AddConvexPolyFilled(points, 8, ImGui::GetColorU32(Alpha(Panel, 0.88f)));
        DrawChamferFrame(draw, min, max, cut, ImGui::GetColorU32(Alpha(TrimGold, 0.85f)), 1.0f);
        DrawChamferFrame(draw, ImVec2(min.x + 3.0f, min.y + 3.0f), ImVec2(max.x - 3.0f, max.y - 3.0f), ImMax(1.0f, cut - 1.5f),
                         ImGui::GetColorU32(Alpha(TrimTitanium, 0.55f)), 1.0f);

        const ImU32 amber = ImGui::GetColorU32(Alpha(LampAmber, 0.85f));
        draw->AddLine(ImVec2(min.x, min.y + cut), ImVec2(min.x + cut, min.y), amber, 2.0f);
        draw->AddLine(ImVec2(max.x - cut, max.y), ImVec2(max.x, max.y - cut), amber, 2.0f);
        return;
    }

    // Terminal: a box in the dim green line with amber corner ticks
    if (TerminalLike())
    {
        const float tick = ImMin(10.0f, ImMin(max.x - min.x, max.y - min.y) * 0.25f);
        const ImU32 amber = ImGui::GetColorU32(LampGreen);

        draw->AddRectFilled(min, max, ImGui::GetColorU32(Alpha(Panel, 0.85f)));
        draw->AddRect(min, max, ImGui::GetColorU32(Alpha(TrimGold, 0.80f)));

        for (int corner = 0; corner < 4; corner++)
        {
            const float x = corner % 2 == 0 ? min.x : max.x, y = corner < 2 ? min.y : max.y;
            const float dx = corner % 2 == 0 ? tick : -tick, dy = corner < 2 ? tick : -tick;

            draw->AddLine(ImVec2(x, y), ImVec2(x + dx, y), amber, 2.0f);
            draw->AddLine(ImVec2(x, y), ImVec2(x, y + dy), amber, 2.0f);
        }

        return;
    }

    // Flat: a light grey card with round corners, a soft shadow under it and a fine border
    if (skin == Skin::Flat)
    {
        draw->AddRectFilled(ImVec2(min.x + 1.0f, min.y + 2.0f), ImVec2(max.x + 1.0f, max.y + 3.0f), ImGui::GetColorU32(ImVec4(0.0f, 0.0f, 0.0f, 0.10f)), 7.0f);
        draw->AddRectFilled(min, max, ImGui::GetColorU32(Panel), 6.0f);
        draw->AddRect(min, max, ImGui::GetColorU32(Metal), 6.0f);
        return;
    }

    const float cut = CardCut();
    ImVec2 points[8];

    // Seat in the cabinet: a dark edge all around, light caught by its lower lip
    DrawChamferFrame(draw, ImVec2(min.x - 1.0f, min.y - 1.0f), ImVec2(max.x + 1.0f, max.y + 1.0f), cut, ImGui::GetColorU32(Shadow), 2.0f);
    draw->AddLine(ImVec2(min.x + cut, max.y + 2.0f), ImVec2(max.x - cut, max.y + 2.0f), ImGui::GetColorU32(Alpha(MetalLight, 0.14f)));

    // Plate
    ChamferPoints(points, min, max, cut);
    draw->AddConvexPolyFilled(points, 8, ImGui::GetColorU32(Alpha(Shade(Graphite, 0.92f), 0.90f)));
    draw->AddRectFilledMultiColor(ImVec2(min.x + cut, min.y), ImVec2(max.x - cut, max.y), ImGui::GetColorU32(ImVec4(1.0f, 1.0f, 1.0f, 0.035f)),
                                  ImGui::GetColorU32(ImVec4(1.0f, 1.0f, 1.0f, 0.035f)), ImGui::GetColorU32(ImVec4(0.0f, 0.0f, 0.0f, 0.12f)),
                                  ImGui::GetColorU32(ImVec4(0.0f, 0.0f, 0.0f, 0.12f)));
    DrawMetal(draw, ImVec2(min.x + cut, min.y + 1.0f), ImVec2(max.x - cut, max.y - 1.0f), 0.12f);

    // Trim: the frame, a fainter line inside it, and the brackets
    const ImU32 trim = ImGui::GetColorU32(Alpha(TrimGold, 0.85f));

    DrawChamferFrame(draw, min, max, cut, trim);
    DrawChamferFrame(draw, ImVec2(min.x + 3.0f, min.y + 3.0f), ImVec2(max.x - 3.0f, max.y - 3.0f), ImMax(1.0f, cut - 1.5f),
                     ImGui::GetColorU32(Alpha(TrimTitanium, 0.60f)));

    const float bracket = ImMin(cut * 2.2f, ImMin(max.x - min.x, max.y - min.y) * 0.25f);
    const ImU32 heavy = ImGui::GetColorU32(TrimGold);

    DrawCornerBracket(draw, min, max, cut, bracket, -1, -1, heavy);
    DrawCornerBracket(draw, min, max, cut, bracket, 1, -1, heavy);
    DrawCornerBracket(draw, min, max, cut, bracket, -1, 1, heavy);
    DrawCornerBracket(draw, min, max, cut, bracket, 1, 1, heavy);
}

// Name band across the top of a card: darker steel under the name, a line of trim below it, and a small mark of
// stripes at its right end.
inline void DrawCardBand(ImDrawList* draw, float left, float top, float right, float bottom)
{
    // New interface: a short green mark at the head of the card and a fine rule under its name
    if (Design())
        return; // the name alone heads the card

    if (shell)
    {
        draw->AddRectFilled(ImVec2(left + 1.0f, top + 6.0f), ImVec2(left + 4.0f, bottom - 4.0f), ImGui::GetColorU32(ShellPal::Green), 1.0f);
        draw->AddLine(ImVec2(left + 1.0f, bottom), ImVec2(right - 1.0f, bottom), ImGui::GetColorU32(ShellPal::Line));
        return;
    }

    // Flat: a darker band under the name with an accent line, so every card has a clear head
    if (skin == Skin::Flat)
    {
        draw->AddRectFilled(ImVec2(left + 1.0f, top + 1.0f), ImVec2(right - 1.0f, bottom), ImGui::GetColorU32(Alpha(GraphiteDeep, 0.55f)), 6.0f,
                            ImDrawFlags_RoundCornersTop);
        draw->AddLine(ImVec2(left + 1.0f, bottom), ImVec2(right - 1.0f, bottom), ImGui::GetColorU32(Alpha(LampGreen, 0.60f)));
        return;
    }

    // Fallout 2: the head of the card in inverse video, following its cut corner
    if (skin == Skin::Crt)
    {
        const float cut = ImMin(8.0f, (bottom - top) * 0.6f);
        const ImVec2 points[5] = { ImVec2(left + cut, top), ImVec2(right - 1.0f, top), ImVec2(right - 1.0f, bottom),
                                   ImVec2(left, bottom), ImVec2(left, top + cut) };

        draw->AddConvexPolyFilled(points, 5, ImGui::GetColorU32(Alpha(LampGreen, 0.80f)));
        return;
    }

    // Terminal: an amber rule under the name
    if (skin != Skin::Industrial)
    {
        draw->AddLine(ImVec2(left + 6.0f, bottom), ImVec2(right - 6.0f, bottom),
                      ImGui::GetColorU32(TerminalLike() ? Alpha(LampGreen, 0.70f) : MetalDark));
        return;
    }

    const float cut = CardCut();

    // Follows the cut corners of the plate it sits on
    const ImVec2 points[6] = { ImVec2(left + cut, top), ImVec2(right - cut, top), ImVec2(right, top + cut),
                               ImVec2(right, bottom),   ImVec2(left, bottom),     ImVec2(left, top + cut) };

    draw->AddConvexPolyFilled(points, 6, ImGui::GetColorU32(Alpha(GraphiteDeep, 0.92f)));
    DrawMetal(draw, ImVec2(left + cut, top + 1.0f), ImVec2(right - cut, bottom), 0.16f);

    const float height = bottom - top;
    const float mark = ImFloor(height * 1.6f);

    if (right - left > mark * 8.0f)
    {
        DrawStripes(draw, ImVec2(right - cut - mark - 4.0f, top + ImFloor(height * 0.30f)),
                    ImVec2(right - cut - 4.0f, bottom - ImFloor(height * 0.30f)), Alpha(StripeYellow, 0.75f), ImMax(2.0f, ImFloor(height * 0.14f)));
    }

    draw->AddLine(ImVec2(left + 3.0f, bottom - 1.0f), ImVec2(right - 3.0f, bottom - 1.0f), ImGui::GetColorU32(Shadow));
    draw->AddLine(ImVec2(left + 3.0f, bottom), ImVec2(right - 3.0f, bottom), ImGui::GetColorU32(Alpha(TrimGold, 0.80f)));
}

// --- Sidebar -------------------------------------------------------------------------------------------------

// Name of a group of tabs: engraved text over a rule, no lamp, nothing to press
inline void GroupPlate(const char* text)
{
    ImGuiWindow* window = ImGui::GetCurrentWindow();

    if (skin == Skin::Crt)
    {
        // Fallout 2: the group name in amber over a double rule
        const std::string name = Upper(text);
        const ImVec2 pos = window->DC.CursorPos;
        const ImVec2 size = TitleTextSize(name.c_str());

        ImGui::Dummy(size);
        AddTitleText(window->DrawList, pos, ImGui::GetColorU32(TitleAmber), name.c_str());

        const float y = ImGui::GetItemRectMax().y + 1.0f;
        window->DrawList->AddLine(ImVec2(pos.x, y), ImVec2(window->WorkRect.Max.x, y), ImGui::GetColorU32(Alpha(TrimGold, 0.85f)));
        window->DrawList->AddLine(ImVec2(pos.x, y + 2.0f), ImVec2(window->WorkRect.Max.x, y + 2.0f),
                                  ImGui::GetColorU32(Alpha(TrimTitanium, 0.70f)));
        ImGui::Dummy(ImVec2(0.0f, 4.0f));
        return;
    }

    if (TerminalLike())
    {
        ImGui::TextColored(TitleAmber, "%s", ("> " + Upper(text)).c_str());
        ImGui::Dummy(ImVec2(0.0f, 2.0f));
        return;
    }

    if (skin == Skin::Flat)
    {
        ImGui::TextColored(TextDim, "%s", Upper(text).c_str());
        ImGui::Dummy(ImVec2(0.0f, 2.0f));
        return;
    }

    ImGui::TextColored(TitleAmber, "%s", text);

    const float y = ImGui::GetItemRectMax().y + 1.0f;

    window->DrawList->AddLine(ImVec2(ImGui::GetItemRectMin().x, y), ImVec2(window->WorkRect.Max.x, y), ImGui::GetColorU32(Metal));
    window->DrawList->AddLine(ImVec2(ImGui::GetItemRectMin().x, y + 1.0f), ImVec2(window->WorkRect.Max.x, y + 1.0f),
                              ImGui::GetColorU32(Shadow));
    ImGui::Dummy(ImVec2(0.0f, 2.0f));
}

// A tab: a key with its pilot lamp. The open one is lit, with its cap in olive and an amber edge.
inline void DrawTabPlate(ImDrawList* draw, const ImVec2& min, const ImVec2& max, bool selected, bool hovered, bool held,
                         const char* text, float scale)
{
    const ImRect bounds(min, max);
    const float textY = min.y + (max.y - min.y - ImGui::GetTextLineHeight()) * 0.5f;

    // Fallout 2: the open tab as a phosphor block with cut corners and an amber bar, the others plain names
    if (skin == Skin::Crt)
    {
        ImVec2 points[8];
        const float cut = ImMin(5.0f, ImFloor((max.y - min.y) * 0.25f));
        ChamferPoints(points, min, max, cut);

        if (selected)
        {
            draw->AddConvexPolyFilled(points, 8, ImGui::GetColorU32(Alpha(LampGreen, held ? 0.70f : 0.85f)));
            draw->AddRectFilled(ImVec2(min.x + 1.0f, min.y + cut), ImVec2(min.x + 4.0f * scale, max.y - cut), ImGui::GetColorU32(LampAmber));
        }
        else if (hovered)
        {
            draw->AddPolyline(points, 8, ImGui::GetColorU32(Alpha(LampAmber, 0.85f)), ImDrawFlags_Closed, 1.0f);
        }

        AddTitleText(draw, ImVec2(min.x + 10.0f * scale, textY), ImGui::GetColorU32(selected ? GraphiteDeep : hovered ? Text : TextDim),
                     Upper(text).c_str());
        return;
    }

    // Terminal: the open tab is the line shown in reverse (amber with dark letters), "> " before the others
    if (TerminalLike())
    {
        if (selected)
            draw->AddRectFilled(min, max, ImGui::GetColorU32(LampGreen));
        else if (hovered)
            draw->AddRect(min, max, ImGui::GetColorU32(Alpha(LampGreen, 0.80f)));

        const std::string label = (selected ? "> " : "  ") + Upper(text);
        draw->AddText(ImVec2(min.x + 6.0f * scale, textY), ImGui::GetColorU32(selected ? GraphiteDeep : hovered ? Text : TextDim),
                      label.c_str());
        return;
    }

    // Flat: a light tint for the open tab with an accent bar at its left, a grey one under the pointer
    if (skin == Skin::Flat)
    {
        if (selected)
        {
            draw->AddRectFilled(min, max, ImGui::GetColorU32(Alpha(LampGreen, 0.12f)), 4.0f);
            draw->AddRectFilled(min, ImVec2(min.x + 3.0f, max.y), ImGui::GetColorU32(LampGreen), 2.0f);
        }
        else if (hovered)
        {
            draw->AddRectFilled(min, max, ImGui::GetColorU32(Alpha(Text, 0.05f)), 4.0f);
        }

        draw->AddText(ImVec2(min.x + 12.0f * scale, textY), ImGui::GetColorU32(selected ? TextTitle : Text), text);
        return;
    }

    DrawKey(draw, bounds, selected ? OliveLit : hovered ? Olive : OliveDim, hovered, held);

    if (selected)
        draw->AddRect(min, max, ImGui::GetColorU32(EdgeAmber), 2.0f);

    const float height = max.y - min.y;

    DrawLamp(draw, ImVec2(ImFloor(min.x + height * 0.5f + 1.0f), ImFloor((min.y + max.y) * 0.5f)), ImFloor(height * 0.5f) - 4.0f,
             selected, hovered, held);

    draw->AddText(ImVec2(min.x + height + 4.0f * scale, min.y + (height - ImGui::GetTextLineHeight()) * 0.5f),
                  ImGui::GetColorU32(selected ? Text : hovered ? Text : TextDim), text);
}

// Size of a key of a selector for words of up to textWidth: room around the word on every side. Square keys
// (the two letters of a language) take the larger of both measures for both.
inline ImVec2 SelectorKeySize(float textWidth, bool square)
{
    const ImGuiStyle& style = ImGui::GetStyle();
    const float height = ImFloor(ImGui::GetTextLineHeight() + style.FramePadding.y * 2.0f + 4.0f);
    const float width = ImFloor(textWidth + (square ? style.FramePadding.x * 2.0f + 2.0f : style.FramePadding.x * 5.0f));

    if (square)
        return ImVec2(ImMax(width, height), ImMax(width, height));

    return ImVec2(width, height);
}

// A key of a selector (language, mode) over its whole rectangle. The chosen one is lit.
inline void DrawSelectorKey(ImDrawList* draw, const ImRect& bounds, bool selected, bool hovered)
{
    const ImVec4 chosen = skin == Skin::Industrial ? ImVec4(0.12f, 0.52f, 0.08f, 1.0f)
                          : skin == Skin::Crt ? ImVec4(0.55f, 0.30f, 0.06f, 1.0f)
                          : TerminalLike() ? Alpha(LampGreen, 0.45f)
                                                   : Alpha(LampGreen, 0.22f);

    DrawKey(draw, bounds, selected ? chosen : hovered ? Olive : OliveDim, hovered, false);
}

// The bar between the two keys of a selector, in the middle of their height. With height 0 it is the plain
// text it always was.
inline void SelectorBar(float height)
{
    if (height <= 0.0f)
    {
        ImGui::TextDisabled("|");
        return;
    }

    const ImVec2 size = ImGui::CalcTextSize("|");
    const ImVec2 pos = ImGui::GetCursorScreenPos();

    ImGui::Dummy(ImVec2(size.x, height));
    ImGui::GetWindowDrawList()->AddText(ImVec2(pos.x, ImFloor(pos.y + (height - size.y) * 0.5f)),
                                        ImGui::GetColorU32(ImGuiCol_TextDisabled), "|");
}
} // namespace IlionTheme
