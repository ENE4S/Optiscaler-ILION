// ILION: the two screens of Frame Gen, as large as each other and with the look of the comparison of generators: which
// generator runs, and what it costs. Every figure is measured or read; what isn't known is a dash.
// Included by menu_common.cpp after ilion_fg_compare.inl.

#pragma execution_character_set(push, "utf-8")

struct MfgCostAreas
{
    ImRect change;    // the change and its label, for the tooltip
    ImVec2 buttonPos; // the capture key, placed by the caller
    ImVec2 buttonSize;
};

// The top line of both: a name at the left, a state at the right and a rule. Returns what is under it
static float ScreenHead(const CompareScreen& screen, float x, float y, float width, float fs, const std::string& name, const std::string& state, ImU32 tone)
{
    screen.Text(screen.bigFont, std::floor(fs * 1.12f), x, y, width * 0.68f, screen.amber, name);
    screen.Text(screen.bigFont, std::floor(fs * 1.12f), x + width * 0.70f, y, width * 0.30f, tone, state, 1);
    y += std::floor(fs * 1.5f);
    screen.Rule(x, y, width);
    return y + std::floor(fs * 0.25f);
}

static void DrawFgScreen(const ImVec2& pos, const ImVec2& size, const FgCrtData& d)
{
    const float fs = ImGui::GetFontSize(), pad = std::floor(fs * 0.8f);
    const CompareScreen screen { ImGui::GetWindowDrawList() };
    screen.Back(pos, size.x, size.y, fs);
    const float x = pos.x + pad, width = size.x - pad * 2.0f, bottom = pos.y + size.y - pad;
    const char* state = d.status == 4   ? CompareText("ACTIVE", "ACTIVO", "ATIVO", "РАБОТАЕТ")
                        : d.status == 3 ? CompareText("PAUSED", "EN PAUSA", "EM PAUSA", "ПАУЗА")
                        : d.status == 2 ? CompareText("LOADED", "CARGADO", "CARREGADO", "ЗАГРУЖЕН")
                        : d.status == 1 ? CompareText("NOT LOADED", "SIN CARGAR", "NÃO CARREGADO", "НЕ ЗАГРУЖЕН")
                                        : CompareText("OFF", "APAGADO", "DESLIGADO", "ВЫКЛ.");
    float y = ScreenHead(screen, x, pos.y + pad * 0.8f, width, fs, "FRAME GEN", state, d.status == 4 ? screen.best : d.status >= 2 ? screen.bright : screen.dim);

    const float big = std::floor(fs * 2.3f), rule = bottom - big - std::floor(fs * 0.3f);
    const std::pair<const char*, std::string> rows[] = {
        { CompareText("ENGINE", "MOTOR", "MOTOR", "ДВИЖОК"), d.engine },
        { CompareText("VARIANT", "VARIANTE", "VARIANTE", "ВАРИАНТ"), d.variant == "classic" ? std::string(Tr("CLASSIC")) : d.variant },
        { d.fromAsi ? "ASI" : "DLL", d.file },
        { CompareText("VERSION", "VERSIÓN", "VERSÃO", "ВЕРСИЯ"), d.version },
    };
    const float step = (rule - y) / (float) std::size(rows);
    for (const auto& [name, value] : rows)
    {
        const float at = y + (step - fs) * 0.5f;
        screen.Text(screen.font, fs, x, at, width * 0.32f, screen.amber, name);
        screen.Text(screen.font, fs, x + width * 0.34f, at, width * 0.66f, value == "-" ? screen.dim : value == Orbita::kTitle ? screen.amber : screen.bright, value, 1);
        y += step;
    }
    screen.Rule(x, rule, width);
    screen.Text(screen.font, fs, x, bottom - big * 0.5f - fs * 0.5f, width * 0.6f, screen.amber, CompareText("MULTIPLIER", "MULTIPLICADOR", "MULTIPLICADOR", "МНОЖИТЕЛЬ"));
    std::string times = d.multiplier;
    std::transform(times.begin(), times.end(), times.begin(), [](unsigned char c) { return c < 128 ? (char) std::toupper(c) : (char) c; });
    screen.Text(screen.bigFont, big, x + width * 0.6f, bottom - big, width * 0.4f, times == "-" ? screen.dim : screen.white, times, 1);
}

// What the change of the real frames is now, or why there is none
static std::string MfgCostChange(double referenceFps, ImU32& tone, const CompareScreen& screen)
{
    const auto& m = mfgCost;
    tone = screen.dim;
    if (m.capturing)
    {
        tone = screen.bright;
        return StrFmt(CompareText("CAPTURING %d/10 s", "CAPTURANDO %d/10 s", "CAPTURANDO %d/10 s", "ЗАМЕР %d/10 с"), (int) std::min(10.0, m.captureMs / 1000.0));
    }
    if (m.notice != MfgCostState::None && Util::MillisecondsNow() - m.noticeAt < 6000.0)
    {
        tone = screen.warn;
        return m.notice == MfgCostState::Canceled ? CompareText("CAPTURE CANCELLED: FG ON", "CAPTURA CANCELADA: FG ACTIVO", "CAPTURA CANCELADA: FG ATIVO", "ОТМЕНЕНО: FG ВКЛ.")
                                                  : CompareText("NOT ENOUGH VALID DATA", "DATOS INSUFICIENTES", "DADOS INSUFICIENTES", "МАЛО ДАННЫХ");
    }
    if (m.unmeasurable)
        return CompareText("REAL FPS NOT MEASURABLE", "FPS REALES NO MEDIBLES", "FPS REAIS NÃO MEDÍVEIS", "FPS НЕ ИЗМЕРИТЬ");
    if (!m.generating)
        return referenceFps > 0.0 ? CompareText("REFERENCE READY", "REFERENCIA LISTA", "REFERÊNCIA PRONTA", "ОСНОВА ГОТОВА")
                                  : CompareText("NO REFERENCE", "SIN REFERENCIA", "SEM REFERÊNCIA", "НЕТ ОСНОВЫ");
    if (referenceFps <= 0.0)
        return CompareText("TURN FG OFF AND CAPTURE 10 s", "APAGA FG Y CAPTURA 10 s", "DESLIGUE FG E CAPTURE 10 s", "ВЫКЛ. FG, ЗАМЕР 10 с");
    if (m.current <= 0.0)
        return CompareText("MEASURING", "MIDIENDO", "MEDINDO", "ИЗМЕРЕНИЕ");

    // A level changes only once the loss is 0.75 points past its limit: no flicker at a limit, no delay elsewhere
    static int level = 0;
    const double loss = (referenceFps - m.current) / referenceFps * 100.0;
    if (level < MfgCostLevel(loss - 0.75) || level > MfgCostLevel(loss + 0.75))
        level = MfgCostLevel(loss);
    if (level < 0)
    {
        tone = CompareScreen::Col(0.35f, 0.85f, 1.00f);
        return StrFmt("+%.0f %% \xC2\xB7 %s", std::fabs(loss), CompareText("GAIN", "GANANCIA", "GANHO", "ПРИРОСТ"));
    }
    const ImU32 tones[] = { screen.best, screen.middle, CompareScreen::Col(1.00f, 0.62f, 0.15f), screen.warn, screen.worst };
    const char* names[] = { CompareText("LOW", "BAJO", "BAIXO", "НИЗКО"), CompareText("MODERATE", "MODERADO", "MODERADO", "УМЕРЕННО"), CompareText("HIGH", "ALTO", "ALTO", "ВЫСОКО"),
                            CompareText("VERY HIGH", "MUY ALTO", "MUITO ALTO", "ОЧ. ВЫСОКО"), CompareText("CRITICAL", "CRÍTICO", "CRÍTICO", "КРИТИЧНО") };
    tone = tones[level];
    return StrFmt("-%.0f %% \xC2\xB7 %s", std::max(0.0, loss), names[level]);
}

static MfgCostAreas DrawCostScreen(const ImVec2& pos, const ImVec2& size)
{
    const auto& m = mfgCost;
    const float fs = ImGui::GetFontSize(), pad = std::floor(fs * 0.8f);
    ImDrawList* draw = ImGui::GetWindowDrawList();
    const CompareScreen screen { draw };
    screen.Back(pos, size.x, size.y, fs);
    const float x = pos.x + pad, width = size.x - pad * 2.0f, bottom = pos.y + size.y - pad;
    const std::string times = m.generating && !m.times.empty() ? "\xC3\x97" + m.times : std::string("-");
    float y = ScreenHead(screen, x, pos.y + pad * 0.8f, width, fs, CompareText("COST OF FRAME GEN", "COSTE DEL FRAME GEN", "CUSTO DO FRAME GEN", "ЦЕНА FRAME GEN"), times,
                         times == "-" ? screen.dim : screen.white);

    // Without FG and now, the real frames of both
    const double before = MfgCostReference();
    const float half = width * 0.5f, big = std::floor(fs * 1.75f), tiny = std::floor(fs * 0.85f);
    const auto figure = [&](float left, const char* name, double value, ImU32 tone)
    {
        screen.Text(screen.font, tiny, left, y, half - pad, screen.amber, name);
        screen.Text(screen.bigFont, big, left, y + tiny * 1.15f, half - pad, value > 0.0 ? tone : screen.dim, value > 0.0 ? StrFmt("%.0f", value) : std::string("---"));
    };
    figure(x, CompareText("WITHOUT FG (REAL FPS)", "SIN FG (FPS REALES)", "SEM FG (FPS REAIS)", "БЕЗ FG (FPS)"), before, screen.best);
    figure(x + half + pad * 0.5f, CompareText("NOW (REAL FPS)", "AHORA (FPS REALES)", "AGORA (FPS REAIS)", "СЕЙЧАС (FPS)"), m.unmeasurable ? 0.0 : m.current, screen.white);
    const float under = y + tiny * 1.15f + big + fs * 0.1f;
    draw->AddLine(ImVec2(x + half, y), ImVec2(x + half, under - fs * 0.1f), screen.rule);
    y = under;
    screen.Rule(x, y, width);
    y += std::floor(fs * 0.25f);

    screen.Text(screen.font, fs, x, y, width * 0.55f, screen.amber, CompareText("ON SCREEN", "EN PANTALLA", "NA TELA", "НА ЭКРАНЕ"));
    screen.Text(screen.font, fs, x + width * 0.55f, y, width * 0.45f, m.total > 0.0 ? screen.bright : screen.dim, m.total > 0.0 ? StrFmt("%.0f FPS", m.total) : std::string("---"), 1);
    y += std::floor(fs * 1.25f);
    const ImVec2 changeMin(x, y);
    ImU32 tone = 0;
    const std::string change = MfgCostChange(before, tone, screen);
    const char* label = CompareText("CHANGE", "VARIACIÓN", "VARIAÇÃO", "РАЗНИЦА");
    const float labelWidth = screen.font->CalcTextSizeA(fs, FLT_MAX, 0.0f, label).x + fs * 0.8f;
    screen.Text(screen.font, fs, x, y, labelWidth, screen.amber, label);
    screen.Text(screen.font, fs, x + labelWidth, y, width - labelWidth, tone, change, 1);
    y += std::floor(fs * 1.3f);
    const ImRect changeArea(changeMin, ImVec2(x + width, y));

    // The interval of every frame shown (generated ones included), the last 120
    const float button = std::floor(fs * 1.6f);
    const ImVec2 a(x, y), b(x + width, bottom - button - std::floor(fs * 0.35f));
    if (b.y - a.y > fs * 1.2f)
    {
        draw->AddRectFilled(a, b, CompareScreen::Col(0.0f, 0.05f, 0.02f, 0.55f), 2.0f);
        draw->AddRect(a, b, screen.rule, 2.0f);
        constexpr size_t samples = 120;
        float sum = 0.0f, peak = 0.0f;
        int valid = 0;
        for (size_t i = plotWidth - samples; i < (size_t) plotWidth; i++)
            if (const float v = gFrameTimes.At(i); v > 0.0f)
                sum += v, peak = std::max(peak, v), valid++;
        if (valid < 30)
            screen.Text(screen.font, tiny, a.x + pad * 0.5f, (a.y + b.y - tiny) * 0.5f, width - pad, screen.dim,
                        CompareText("NO DATA AVAILABLE", "DATOS NO DISPONIBLES", "DADOS INDISPONÍVEIS", "НЕТ ДАННЫХ"));
        else
        {
            // The scale: twice the average, or the highest peak when lower; higher peaks are clipped at the top
            const float average = sum / valid, top = std::max(average * 2.0f, std::min(peak, average * 4.0f));
            const ImVec2 plotMin(a.x + 3.0f, a.y + 3.0f), plotMax(b.x - 3.0f, b.y - 3.0f);
            ImVec2 points[samples];
            int n = 0;
            for (size_t i = 0; i < samples; i++)
                if (const float raw = gFrameTimes.At(plotWidth - samples + i); raw > 0.0f)
                    points[n++] = ImVec2(plotMin.x + (plotMax.x - plotMin.x) * i / (samples - 1), plotMax.y - (plotMax.y - plotMin.y) * (std::min(top, raw) / top));
            draw->PushClipRect(plotMin, plotMax, true);
            draw->AddPolyline(points, n, screen.best, 0, 1.4f);
            draw->PopClipRect();
            screen.Text(screen.font, tiny, a.x + pad * 0.5f, a.y + 2.0f, width - pad, screen.amber, StrFmt("%s %.1f ms", CompareText("FRAME", "FOTOGRAMA", "QUADRO", "КАДР"), average));
        }
    }
    return { changeArea, ImVec2(x, bottom - button), ImVec2(width, button) };
}

// The key of the screen, in its own colours
static bool ScreenKey(const char* id, const std::string& text, const ImVec2& pos, const ImVec2& size, bool usable)
{
    ImGui::SetCursorScreenPos(pos);
    ImGui::BeginDisabled(!usable);
    const bool pressed = ImGui::InvisibleButton(id, size);
    ImGui::EndDisabled();
    const bool over = usable && ImGui::IsItemHovered();
    ImDrawList* draw = ImGui::GetWindowDrawList();
    const CompareScreen screen { draw };
    const ImVec2 max(pos.x + size.x, pos.y + size.y);
    draw->AddRectFilled(pos, max, usable ? CompareScreen::Col(1.0f, 0.72f, 0.10f, over ? 0.30f : 0.14f) : CompareScreen::Col(0.0f, 0.05f, 0.02f, 0.55f), 3.0f);
    draw->AddRect(pos, max, usable ? screen.amber : screen.rule, 3.0f);
    const float fs = ImGui::GetFontSize();
    screen.Text(screen.font, fs, pos.x + fs * 0.5f, pos.y + (size.y - fs) * 0.5f, size.x - fs, usable ? screen.bright : screen.dim, text, 2);
    return pressed;
}

#pragma execution_character_set(pop)
