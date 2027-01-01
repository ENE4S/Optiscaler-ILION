// ILION: the pages of the Industrial interface. The settings of each section in equal framed boxes, what it does now under
// them, and at the bottom bars that open the complete cards, so every option is one press away and none is lost.
// Included inside RenderIlionShell after the pages of the modern designs, whose blocks it shares.

    constexpr float boxH = 92.f, barH = 42.f, gapI = 12.f;
    if (framed)
        IlionTheme::Tiles::page.gap = gapI;
    else
        IlionTheme::Tiles::page.gap = 16.f;

    // A framed box with something of its own in it, in the letter of the cards; a card drawn there leaves its edge and title
    const auto FlowBox = [&](const char* id, ImVec2 p, ImVec2 q, const char* title, const auto& draw)
    {
        if (title != nullptr)
            IlionTheme::Tiles::Frame(dl, P(p), P(q), title);
        PushContentStyle();
        ImGui::PushFont(fUi, U(17.f));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, Sz(10.f, 6.f));
        const bool open = BeginArea(id, ImVec2(p.x + 15.f, p.y + (title != nullptr ? 45.f : 0.f)), ImVec2(q.x - 8.f, q.y - 6.f));
        if (open)
        {
            ScopedCard::bare = true;
            ScopedCard::bareTitled = false;
            draw();
            ScopedCard::bare = false;
        }
        ImGui::EndChild();
        ImGui::PopStyleVar(2);
        ImGui::PopFont();
        PopContentStyle();
    };
    // One box of the complete interface by its id
    const auto CardBox = [&](const char* id, ImVec2 p, ImVec2 q, const char* title, int tab, const ShellLayout& layout)
    { FlowBox(id, p, q, title, [&]() { RenderMenuTabBody(ctx, tab, true, &layout, 0); }); };

    // Settings of one matter side by side in a framed box, each with what it does; empty: why there are none
    const auto SheetPage = [&](const char* id, ImVec2 p, ImVec2 q, const char* title, const char* empty, const auto& draw, int columns = 0)
    {
        int shown = 0;
        IlionTheme::Tiles::sheetNext = IlionTheme::Tiles::explainNext = true;
        TilePage(id, p, q,
                 [&]()
                 {
                     IlionTheme::Tiles::page.open = true;
                     draw();
                     IlionTheme::Tiles::page.open = false;
                     shown = IlionTheme::Tiles::page.index;
                 },
                 columns, false, { title });
        IlionTheme::Tiles::sheetNext = IlionTheme::Tiles::explainNext = false;
        if (shown == 0)
        {
            const float size = IlionTheme::Tiles::FitSize(fUi, U(17.f), U(12.f), U(q.x - p.x - 40.f) / IlionTheme::letter, empty) / U(1.f);
            Text(fUi, size, ImVec2((p.x + q.x - Measure(fUi, size, empty).x) * 0.5f, (p.y + 36.f + q.y - size) * 0.5f), pal::Text2, empty);
        }
    };
    // The upscalers of the disk looked for again
    const auto RescanRow = [&]()
    {
        IlionTheme::Tiles::Name(Lx("List of versions", "Lista de versiones", "Lista de versões", "Список версий"));
        if (IlionTheme::Button(Lx("Rescan##iUpRescan", "Buscar otra vez##iUpRescan", "Buscar de novo##iUpRescan", "Искать снова##iUpRescan")))
            RescanSrVariants();
    };
    // Panels side by side whose rows say what they do
    const auto PanelPage = [&](const char* id, ImVec2 p, ImVec2 q, const auto& draw, std::initializer_list<const char*> panels)
    {
        IlionTheme::Tiles::explainNext = true;
        TilePage(id, p, q, draw, 0, false, panels);
        IlionTheme::Tiles::explainNext = false;
    };

    // Lines of name and value with their pilot
    struct FactLine
    {
        const char* name;
        std::string value;
        ImVec4 colour;
        Led led;
        std::string tip = {}; // what it means, on hover
    };
    // A value in the room there is: words end in dots, a path or a sum of one word keeps its end
    const auto Shorten = [&](const std::string& value, float size, float room)
    {
        if (Measure(fUi, size, value.c_str()).x <= room)
            return value;
        std::string cut = value.find('\\') == std::string::npos ? IlionTheme::Tiles::FitLines(fUi, U(size), U(room), U(size + 1.f), value) : std::string();
        if (!cut.empty())
            return cut;
        for (size_t from = 1; from < value.size(); from++)
            if (((unsigned char) value[from] & 0xC0) != 0x80 && Measure(fUi, size, (cut = "..." + value.substr(from)).c_str()).x <= room)
                return cut;
        return std::string("...");
    };
    const auto FactBox = [&](ImVec2 p, ImVec2 q, const char* title, const std::vector<FactLine>& lines, int columns = 1)
    {
        IlionTheme::Tiles::Frame(dl, P(p), P(q), title);
        if (lines.empty())
            return;
        if (columns > 1)
        {
            // Side by side, read by lines
            const int rows = ((int) lines.size() + columns - 1) / columns;
            const float top = p.y + IlionTheme::Tiles::frameHead + 3.f, each = (q.y - 4.f - top) / rows, wide = (q.x - p.x) / columns;
            for (int i = 0; i < (int) lines.size(); i++)
            {
                const int col = i % columns, row = i / columns;
                const auto& line = lines[i];
                const float x = p.x + wide * col, middle = top + each * (row + 0.5f);
                LedAt(dl, ImVec2(x + 20.f, middle), 4.5f, line.led);
                const float nameSize = IlionTheme::Tiles::FitSize(fUi, U(16.f), U(12.f), U(wide * 0.5f) / IlionTheme::letter, line.name) / U(1.f), names = Measure(fUi, nameSize, line.name).x;
                Text(fUi, nameSize, ImVec2(x + 36.f, middle - nameSize * 0.5f), pal::Text2, line.name);
                const float room = wide - 36.f - 15.f - names - 12.f;
                const std::string value = Shorten(line.value, 12.f, room);
                if ((!line.tip.empty() || value != line.value) && ImGui::IsWindowHovered() && ImGui::IsMouseHoveringRect(P(x, middle - each * 0.5f), P(x + wide, middle + each * 0.5f)))
                    WrappedTooltip("%s", line.tip.empty() ? line.value.c_str() : line.tip.c_str());
                const float size = IlionTheme::Tiles::FitSize(fUi, U(17.f), U(12.f), U(room) / IlionTheme::letter, value.c_str()) / U(1.f);
                Text(fUi, size, ImVec2(x + wide - 15.f - Measure(fUi, size, value.c_str()).x, middle - size * 0.5f), line.colour, value.c_str());
                if (col > 0)
                    dl->AddLine(P(x, middle - each * 0.5f + 3.f), P(x, middle + each * 0.5f - 3.f), Col(pal::Line), 1.f);
                if (row > 0)
                    dl->AddLine(P(x + 15.f, middle - each * 0.5f), P(x + wide - 15.f, middle - each * 0.5f), Col(pal::Line, 0.6f), 1.f);
            }
            return;
        }
        const float top = p.y + IlionTheme::Tiles::frameHead + 4.f, each = (q.y - 6.f - top) / (float) lines.size();
        for (size_t i = 0; i < lines.size(); i++)
        {
            const auto& line = lines[i];
            const float middle = top + each * (i + 0.5f), left = p.x + 36.f, names = Measure(fUi, 16.f, line.name).x;
            LedAt(dl, ImVec2(p.x + 20.f, middle), 4.5f, line.led);
            Text(fUi, 16.f, ImVec2(left, middle - 8.f), pal::Text2, line.name);
            const float room = q.x - 15.f - left - names - 14.f, size = IlionTheme::Tiles::FitSize(fUi, U(17.f), U(12.5f), U(room) / IlionTheme::letter, line.value.c_str()) / U(1.f);
            const std::string value = Shorten(line.value, size, room);
            Text(fUi, size, ImVec2(q.x - 15.f - Measure(fUi, size, value.c_str()).x, middle - size * 0.5f), line.colour, value.c_str());
            if (i > 0)
                dl->AddLine(P(p.x + 15.f, top + each * i), P(q.x - 15.f, top + each * i), Col(pal::Line, 0.6f), 1.f);
            if ((!line.tip.empty() || value != line.value) && ImGui::IsWindowHovered() && ImGui::IsMouseHoveringRect(P(p.x, middle - each * 0.5f), P(q.x, middle + each * 0.5f)))
                WrappedTooltip("%s", line.tip.empty() ? line.value.c_str() : line.tip.c_str());
        }
    };

    // A card that gives its words or its figures without being seen
    const auto HiddenDraw = [&](const auto& draw)
    {
        const ImVec2 cursor = ImGui::GetCursorScreenPos();
        ImGui::PushClipRect(ImVec2(-9000.0f, -9000.0f), ImVec2(-9000.0f, -9000.0f), false);
        ImGui::SetCursorScreenPos(ImVec2(cursor.x, -20000.0f));
        ImGui::PushID("##hidden");
        ImGui::BeginDisabled();
        draw();
        ImGui::EndDisabled();
        ImGui::PopID();
        ImGui::SetCursorScreenPos(cursor);
        ImGui::PopClipRect();
    };
    // The lines of state a card gives as data
    std::list<std::vector<StateFact>> cardFacts; // they live while the page is drawn
    const auto LinesOf = [&](const std::vector<StateFact>& facts, std::initializer_list<const char*> only = {})
    {
        std::vector<FactLine> lines;
        for (const auto& fact : facts)
        {
            if (only.size() > 0 && std::none_of(only.begin(), only.end(), [&](const char* k) { return strcmp(k, fact.key) == 0; }))
                continue;
            const auto same = [&](const ImVec4& c) { return fact.lamp.x == c.x && fact.lamp.y == c.y; };
            lines.push_back({ fact.name.c_str(), fact.value, fact.colour, fact.led <= 0 ? Led::Off : same(pal::Red) ? Led::Red : same(pal::Orange) ? Led::Orange : same(pal::Yellow) ? Led::Yellow : Led::Green });
        }
        return lines;
    };
    const auto DataOf = [&](const auto& draw) -> const std::vector<StateFact>&
    {
        auto& facts = cardFacts.emplace_back();
        stateFacts = &facts;
        draw();
        stateFacts = nullptr;
        return facts;
    };
    const auto FactsOf = [&](const auto& draw) { return LinesOf(DataOf(draw)); };

    // The regulator of latency: its three ways with what each does, and what it is doing
    const auto RegulatorPanel = [&](ImVec2 p, ImVec2 q)
    {
        IlionTheme::Tiles::Frame(dl, P(p), P(q), Tr("Latency regulator"));
        const float top = p.y + IlionTheme::Tiles::frameHead + 8.f, state_ = 52.f, gap = 6.f, each = (q.y - state_ - top - gap * 2.f) / 3.f, left = p.x + 10.f, right = q.x - 10.f;
        const int level = IlionRegulator::CurrentLevel();
        for (int i = 0; i < 3; i++)
        {
            const ImVec2 a(left, top + i * (each + gap)), b(right, a.y + each);
            const bool on = i == level;
            At(a.x, a.y);
            ImGui::PushID(i);
            if (ImGui::InvisibleButton("##iRegulator", Sz(b.x - a.x, b.y - a.y)))
                config->IlionLatencyRegulator = i;
            ImGui::PopID();
            dl->AddRectFilled(P(a), P(b), Col(ImGui::IsItemHovered() || on ? pal::PanelHi : pal::Field), U(4.f));
            dl->AddRect(P(a), P(b), Col(on ? IlionTheme::Chosen() : pal::Line), U(4.f), 0, U(on ? 1.5f : 1.f));
            LedAt(dl, ImVec2(a.x + 16.f, a.y + 17.f), 4.5f, on ? Led::Green : Led::Off);
            Text(fUi, 17.f, ImVec2(a.x + 32.f, a.y + 8.f), on ? pal::Text : pal::Text2, Tr(latencyRegulatorNames[i]));
            const float wide = b.x - a.x - 44.f, room = b.y - a.y - 33.f - (Fs(14.f) - 14.f);
            float size = 14.f;
            const char* tip = Tr(latencyRegulatorTips[i]);
            while (size > 12.f && fUi->CalcTextSizeA(U(Fs(size)), FLT_MAX, U(wide), tip).y > U(room))
                size -= 0.5f;
            const std::string text = IlionTheme::Tiles::FitLines(fUi, U(Fs(size)), U(wide), U(room), tip);
            dl->AddText(fUi, U(Fs(size)), P(a.x + 32.f, a.y + 30.f + Fs(14.f) - 14.f), Col(pal::Text2), text.c_str(), nullptr, U(wide));
        }
        ImVec4 colour;
        const std::string now = LatencyRegulatorText(colour);
        const float middle = q.y - state_ * 0.5f;
        const float wide = right - left - 32.f;
        float size = 15.f;
        while (size > 12.f && fUi->CalcTextSizeA(U(Fs(size)), FLT_MAX, U(wide), now.c_str()).y > U(38.f))
            size -= 0.5f;
        const std::string shown = IlionTheme::Tiles::FitLines(fUi, U(Fs(size)), U(wide), U(40.f), now);
        const float tall = fUi->CalcTextSizeA(U(Fs(size)), FLT_MAX, U(wide), shown.c_str()).y / U(1.f);
        const auto status = IlionRegulator::CurrentState();
        LedAt(dl, ImVec2(left + 16.f, middle), 4.5f, level == 0 ? Led::Off : status == IlionRegulator::Status::Active ? Led::Green : Led::Yellow);
        dl->AddText(fUi, U(Fs(size)), P(left + 32.f, middle - tall * 0.5f), Col(level == 0 ? pal::Text2 : pal::Text), shown.c_str(), nullptr, U(wide));
    };

    // What frame generation does now: chosen, loaded, generating; with all of it on its page, short on Home
    const auto FgLines = [&](bool whole)
    {
        fgQuickPart = 3;
        RenderFgQuickControls(ctx); // gives the words, draws nothing
        fgQuickPart = 0;
        auto status = IlionDynamicMfg::Get();
        // With FG off nobody else counts: the same measure as the cost screen
        if (!mfgCost.generating && !mfgCost.unmeasurable && mfgCost.current > 0.0 && !status.baseMeasured)
        {
            status.baseFps = (float) mfgCost.current, status.baseMeasured = true;
            if (!status.finalMeasured && mfgCost.total > 0.0)
                status.finalFps = (float) mfgCost.total, status.finalMeasured = true;
        }
        std::vector<FactLine> lines;
        // ORBITA's name in its amber
        const auto named = [](const std::string& value, const ImVec4& tone) { return value.find(Orbita::kTitle) != std::string::npos ? IlionTheme::RadioactiveAmber : tone; };
        lines.push_back({ Lx("Chosen", "Elegido", "Escolhido", "Выбрано"), fgWords.chosen, named(fgWords.chosen, pal::Text), Led::Off });
        lines.push_back({ Lx("Loaded", "Cargado", "Carregado", "Загружено"), fgWords.loaded, fgWords.same ? named(fgWords.loaded, pal::Text) : pal::Orange, fgWords.same ? Led::Green : Led::Orange });
        lines.push_back({ Lx("Generating", "Generando", "Gerando", "Генерирует"), fgWords.active, fgWords.led == Led::Green ? named(fgWords.active, pal::Text) : fgWords.led == Led::Red ? pal::Red : pal::Text2, fgWords.led });
        const char* none = Lx("not measured", "sin medir", "sem medir", "не измерено");
        const auto count = [&](float fps) { return fps > 0.0f ? StrFmt("%.0f", fps) : std::string("-"); };
        if (!whole)
        {
            lines.push_back({ Lx("Real and on screen", "Reales y en pantalla", "Reais e na tela", "Реальные и на экране"),
                              status.baseMeasured && status.finalMeasured ? StrFmt("%.0f  ->  %.0f FPS", status.baseFps, status.finalFps) : std::string(none),
                              status.baseMeasured && status.finalMeasured ? pal::Text : pal::Text2, Led::Off });
            return lines;
        }
        if (!fgWords.streamline.empty())
            lines.push_back({ "Streamline FG", fgWords.streamline, pal::Text, Led::Off });
        // The multiplier asked for, the one counted and the one its backend says: they can differ
        std::string times = "-";
        if (status.requested > 0 || status.multiplier > 0)
        {
            times = StrFmt(Lx("%s asked, %s counted", "%s pedido, %s medido", "%s pedido, %s medido", "запрошено %s, измерено %s"), status.requested > 0 ? StrFmt("%dX", status.requested).c_str() : "-",
                           status.multiplier > 0 ? IlionDynamicMfg::TimesX(status).c_str() : "-");
            if (status.reported > 0)
                times += StrFmt(Lx(", it says %dX", ", él dice %dX", ", ele diz %dX", ", сообщает %dX"), status.reported);
        }
        lines.push_back({ Lx("Multiplier", "Multiplicador", "Multiplicador", "Множитель"), times, pal::Text, Led::Off });
        lines.push_back({ Lx("Game's FPS", "FPS del juego", "FPS do jogo", "FPS игры"), status.baseMeasured ? count(status.baseFps) : std::string(none), pal::Text, Led::Off });
        if (status.generatedFps > 0.0f)
            lines.push_back({ Lx("Generated", "Generados", "Gerados", "Сгенерировано"), count(status.generatedFps), pal::Text, Led::Off });
        lines.push_back({ Lx("On screen", "En pantalla", "Na tela", "На экране"), status.finalMeasured ? count(status.finalFps) : std::string(none), IlionTheme::InfoCyan, Led::Off });
        const auto output = InputCommon::active_output();
        std::string limiter = status.limiter == IlionDynamicMfg::Limiter::Reflex             ? std::string("Reflex")
                              : status.limiter == IlionDynamicMfg::Limiter::LowLatencyOutput ? IlionLatency::TechText(output)
                              : status.limiter == IlionDynamicMfg::Limiter::OptiScaler       ? std::string("OptiScaler")
                                                                                             : std::string(Tr("none"));
        if (status.limitFps > 0.0f)
            limiter += StrFmt(", %.0f FPS", status.limitFps);
        lines.push_back({ Lx("Limiter", "Limitador", "Limitador", "Ограничитель"), limiter, pal::Text, Led::Off });
        return lines;
    };

    // The bars of a page: equal, along its bottom; the one open is lit. Returns which, or -1
    const auto Bars = [&](ImVec2 p, ImVec2 q, const char* page, const std::vector<const char*>& names) -> int
    {
        static std::map<std::string, int> open;
        int& now = open.try_emplace(page, -1).first->second;
        if (now >= (int) names.size())
            now = -1;
        const float width = (q.x - p.x - gapI * (names.size() - 1)) / names.size(), y = q.y - barH;
        ImGui::PushID(page);
        for (int i = 0; i < (int) names.size(); i++)
        {
            const float x = p.x + i * (width + gapI);
            At(x, y);
            ImGui::PushID(i);
            if (Button("##bar", "", ImVec2(width, barH), now == i, IlionTheme::Chosen(), 17.f))
                now = now == i ? -1 : i;
            ImGui::PopID();
            const float size = IlionTheme::Tiles::FitSize(fUi, U(17.f), U(12.f), U(width - 60.f) / IlionTheme::letter, names[i]) / U(1.f);
            Text(fUi, size, ImVec2(x + 15.f, y + (barH - size) * 0.5f), now == i ? pal::Text : pal::Text2, names[i]);
            const float cx = x + width - 22.f, cy = y + barH * 0.5f, d = now == i ? -4.f : 4.f; // it opens over the page
            dl->AddTriangleFilled(P(cx - 6.f, cy + d), P(cx + 6.f, cy + d), P(cx, cy - d), Col(now == i ? IlionTheme::Chosen() : pal::Text2));
        }
        ImGui::PopID();
        return now;
    };

    // Clean Olive and the modern designs are a choice, said once
    const auto StyleNotice = [&](ImVec2 p, ImVec2 q)
    {
        PanelRect(p, q, false, &pal::Yellow);
        const float middle = (p.y + q.y) * 0.5f;
        Text(fUi, 18.f, ImVec2(p.x + 18.f, middle - 9.f), pal::Yellow, Lx("New: ILION has other styles", "Nuevo: ILION tiene otros estilos", "Novo: o ILION tem outros estilos", "Новое: у ILION есть другие стили"));
        const float after = p.x + 18.f + Measure(fUi, 18.f, Lx("New: ILION has other styles", "Nuevo: ILION tiene otros estilos", "Novo: o ILION tem outros estilos", "Новое: у ILION есть другие стили")).x + 18.f;
        Text(fUi, 16.f, ImVec2(after, middle - 8.f), pal::Text2,
             Lx("You come back whenever you want in Personal.", "Vuelves cuando quieras desde Personal.", "Volte quando quiser em Pessoal.", "Вернуться можно в любой момент: раздел «Личное»."));
        const auto seen = [&]()
        {
            config->MenuStyleSeen = true;
            config->SaveMenuPreferences();
        };
        At(q.x - 284.f, p.y + 6.f);
        if (Button("##tryStyle", Lx("Try it", "Probar", "Testar", "Попробовать"), ImVec2(130.f, q.y - p.y - 12.f), true, pal::Green, 16.f))
        {
            seen();
            ChooseUiStyle(config, 2);
        }
        At(q.x - 142.f, p.y + 6.f);
        if (Button("##keepStyle", Lx("Not now", "Ahora no", "Agora não", "Не сейчас"), ImVec2(130.f, q.y - p.y - 12.f), false, pal::Green, 16.f))
            seen();
    };

    const auto IndustrialHome = [&](ImVec2 p, ImVec2 q)
    {
        if (!olive && !config->MenuStyleSeen.value_or_default())
        {
            StyleNotice(p, ImVec2(q.x, p.y + 44.f));
            p.y += 44.f + gapI;
        }
        // The nine settings of the modules, what is turned on and off, and what each module does now
        const float info = 158.f, row = (q.y - p.y - info - gapI * 4.f) / 4.f, second = p.y + (row + gapI) * 3.f, third_ = q.y - info;
        TilePage("##iHome", p, ImVec2(q.x, second - gapI), HomeTiles, 3, true);
        // Each switch under the column of its module: the image, frame generation, and latency with what is seen in the game
        const bool ray = OpenRrUiAllowed(config);
        const float third = (q.x - p.x - gapI * 2.f) / 3.f;
        const auto switches = [&](const char* id, int n, int count, const auto& draw)
        { TilePage(id, ImVec2(p.x + n * (third + gapI), second), ImVec2(p.x + n * (third + gapI) + third, second + row), draw, count); };
        switches("##iHomeSw0", 0, 2, [&]() { HomeSwitch(ray ? swRay : swColour); HomeSwitch(swNeural); });
        switches("##iHomeSw1", 1, ray ? 2 : 1,
                 [&]()
                 {
                     FgSwitchBlock([&]() { FgPart(1); });
                     if (ray)
                         HomeSwitch(swColour);
                 });
        switches("##iHomeSw2", 2, 2, [&]() { VsyncBlock(); HomeSwitch(swOverlay); });

        const float width = (q.x - p.x - gapI * 2.f) / 3.f;
        const auto column = [&](int n) { return p.x + n * (width + gapI); };
        {
            std::vector<FactLine> lines;
            const bool on = upscalerOn && feature != nullptr;
            lines.push_back({ Lx("In use", "En uso", "Em uso", "Работает"), rayUpscales ? std::string("Ray Reconstruction (OpenRR)") : on || upscalerIdle ? UpscalerLabel(feature) : std::string(Tr("None")),
                              on || rayUpscales ? IlionTheme::InfoGold : pal::Text2, on || rayUpscales ? Led::Green : upscalerIdle ? Led::Yellow : Led::Off });
            const bool sized = on && feature->RenderWidth() > 0;
            const float factor = sized ? (float) feature->TargetWidth() / feature->RenderWidth() : 0.0f;
            lines.push_back({ Lx("Resolution", "Resolución", "Resolução", "Разрешение"),
                              sized ? StrFmt("%ux%u  ->  %ux%u", feature->RenderWidth(), feature->RenderHeight(), feature->TargetWidth(), feature->TargetHeight())
                              : rayUpscales ? StrFmt("%ux%u  ->  %ux%u", rayNow.telemetry.renderW, rayNow.telemetry.renderH, rayNow.telemetry.outputW, rayNow.telemetry.outputH)
                                            : std::string("-"),
                              sized || rayUpscales ? IlionTheme::InfoCyan : pal::Text2, Led::Off });
            lines.push_back({ Lx("Factor", "Factor", "Fator", "Множитель"),
                              sized ? StrFmt(Lx("%.2fx, %.0f%% of the pixels", "%.2fx, %.0f%% de los píxeles", "%.2fx, %.0f%% dos pixels", "%.2fx, %.0f%% пикселей"), factor, 100.0f / (factor * factor)) : std::string("-"),
                              sized ? pal::Text : pal::Text2, Led::Off });
            double sum = 0.0;
            int count = 0;
            for (const double ms : state.upscaleTimes)
                if (ms > 0.0)
                    sum += ms, count++;
            const bool timed = on && count > 0 && state.UpscalerTimed();
            lines.push_back({ Lx("Upscaler time", "Tiempo del escalador", "Tempo do upscaler", "Время апскейлера"), timed ? StrFmt("%.2f ms", sum / count) : std::string("-"), timed ? pal::Green : pal::Text2, Led::Off });
            FactBox(ImVec2(column(0), third_), ImVec2(column(0) + width, q.y), kSections[1].name[li], lines);
        }
        FactBox(ImVec2(column(1), third_), ImVec2(column(1) + width, q.y), kSections[2].name[li], FgLines(false));
        {
            IlionLatency::MenuWants();
            const auto latency = IlionLatency::Get(LatencyReducerId());
            const bool valid = state.swapchainApi == DX12 && latency.valid && latency.system >= 0.0;
            const auto output = InputCommon::active_output();
            const bool reducing = InputCommon::low_latency_on() && output != LowLatencyMode::None;
            const auto regulator = IlionRegulator::CurrentState();
            const float limit = config->FramerateLimit.value_or_default();
            FactBox(ImVec2(column(2), third_), q, kSections[3].name[li],
                    { { Lx("Method in use", "Método en uso", "Método em uso", "Метод"),
                        IlionLatency::TechText(output),
                        reducing ? pal::Text : pal::Text2, reducing ? Led::Green : output != LowLatencyMode::None ? Led::Yellow : Led::Off },
                      { Lx("ILION latency (estimated)", "Latencia ILION (estimada)", "Latência ILION (estimada)", "Задержка ILION (оценка)"), valid ? StrFmt("%.1f ms", latency.system) : std::string("-"),
                        valid ? IlionTheme::LatencyLevel(latency.system) : pal::Text2, Led::Off },
                      { Lx("FPS limit", "Límite de FPS", "Limite de FPS", "Лимит FPS"), limit > 0.5f ? StrFmt("%.0f", limit) : std::string(Lx("None", "Sin límite", "Sem limite", "Нет")), pal::Text,
                        limit > 0.5f ? Led::Green : Led::Off },
                      { Lx("Latency regulator", "Regulador", "Regulador", "Регулятор"),
                        regulator == IlionRegulator::Status::Off      ? std::string(IlionTheme::Tiles::offOn[0])
                        : regulator == IlionRegulator::Status::Active ? std::string(IlionTheme::Tiles::offOn[1])
                                                                      : std::string(Lx("Waiting", "En pausa", "Em pausa", "Пауза")),
                        pal::Text, regulator == IlionRegulator::Status::Active ? Led::Green : regulator == IlionRegulator::Status::Off ? Led::Off : Led::Yellow } });
        }
    };

    // The settings of reprojection have no translation of their own
    const auto NameReprojection = [&]()
    {
        auto& page = IlionTheme::Tiles::page;
        page.alias["Active##5"] = Lx("Reprojection", "Reproyección", "Reprojeção", "Репроекция");
        page.alias["Follow"] = Lx("Follows", "Sigue a", "Segue", "Следует за");
        page.alias["Edge fill"] = Lx("Edge fill", "Relleno", "Preencher", "Заполнение");
        page.alias["Edge blend"] = Lx("Edge blend", "Mezcla", "Mistura", "Смешение");
        page.alias["Show static elements"] = Lx("Show static elements", "Ver elementos fijos", "Ver elementos fixos", "Показать неподвижное");
        page.alias["Depth cutoff"] = Lx("Depth cut", "Fondo", "Fundo", "Глубина");
        page.alias["Cutoff expand"] = Lx("Wider cut", "Más corte", "Mais corte", "Шире");
        page.alias["Remember surroundings"] = Lx("Remember surroundings", "Recordar el entorno", "Lembrar o entorno", "Помнить окружение");
        page.alias["Auto##parallax"] = Lx("Automatic distance", "Distancia automática", "Distância automática", "Авторасстояние");
        page.alias["Distance scale"] = Lx("Distance", "Distancia", "Distância", "Дистанция");
        page.alias["Read mouse as late as possible"] = Lx("Read the mouse late", "Leer tarde el ratón", "Ler tarde o mouse", "Поздний опрос мыши");
        page.alias["Detect third person"] = Lx("Detect third person", "Detectar 3.ª persona", "Detectar 3.ª pessoa", "Определять 3-е лицо");
        page.alias["Keep up with"] = Lx("Keeps up with", "Acompaña", "Acompanha", "Следит");
        page.alias["Auto##wait"] = Lx("Automatic wait", "Espera automática", "Espera automática", "Автоожидание");
        page.alias["Longest wait"] = Lx("Longest wait", "Espera máxima", "Espera máxima", "Макс. ожидание");
    };

    // The page of a sub-section; false: it keeps its cards as they are
    const auto IndustrialPage = [&](const Sub& sub, ImVec2 p, ImVec2 q) -> bool
    {
        const auto is = [&](const char* name) { return strcmp(sub.name[0], name) == 0; };
        const int tab = tabIndex(sub.tab);
        const bool narrow = q.x - p.x < 900.f; // Compact: two columns where the whole window has three
        const float width = narrow ? (q.x - p.x - gapI) * 0.5f : (q.x - p.x - gapI * 2.f) / 3.f;
        const auto column = [&](int n) { return p.x + n * (width + gapI); };
        const ImVec2 above(q.x, q.y - barH - gapI); // the page without its bars
        const auto Complete = [&](ImVec2 from, const char* id, const ShellLayout* layout, int flow) { tabPanel(tab, from, above, id, layout, flow); };

        if (is("Generation"))
        {
            const float chosen = narrow ? 84.f * 2.f + gapI : boxH;
            TilePage("##iFg", p, ImVec2(q.x, p.y + chosen),
                     [&]()
                     {
                         FgSourceBlocks({ "FG Input" });
                         FgSourceBlocks({ "FG Output", "FG Nvngx", "FG Nvngx Replacement" });
                         FgPart(2);
                         FgSwitchBlock([&]() { FgPart(1); });
                         if (narrow)
                             LimitBlock();
                     },
                     narrow ? 3 : 5);
            const float body = p.y + chosen + gapI;
            // Two or three controls of the interface don't make a page: they go with the options of the generator
            static int interfaceRows = 0, optionRows = 0;
            static double interfaceAt = -10.0;
            const auto GeneratorOptions = [&]()
            {
                NameReprojection();
                const bool inlined = shellFgQuickInline, apart = shellFgInstrumentsApart;
                shellFgQuickInline = false;
                shellFgInstrumentsApart = true;
                pluginTabsCounting = true; // in their own box
                IlionTheme::Tiles::Never({ "FG Input", "FG Output", "FG Nvngx", "FG Nvngx Replacement", "OverrideDlssgRatio", "Override DLSSG Ratio###OverrideDlssgRatio" }); // the multiplier above
                RenderFrameGenerationSelection(ctx);
                pluginTabsCounting = false;
                shellFgQuickInline = inlined;
                shellFgInstrumentsApart = apart;
                RenderFrameGenerationRuntimeSettings(ctx);
                IlionTheme::Tiles::Never({});
                if (interfaceRows <= 3)
                    RenderFgUiAndAdvanced(ctx);
            };
            if (ImGui::GetTime() - interfaceAt > 1.0)
            {
                interfaceAt = ImGui::GetTime();
                const auto count = [&](const char* id, int& rows, const auto& draw)
                {
                    TilePage(id, ImVec2(p.x, body), above,
                             [&]()
                             {
                                 IlionTheme::Tiles::page.probe = IlionTheme::Tiles::page.open = true;
                                 draw();
                                 IlionTheme::Tiles::page.probe = IlionTheme::Tiles::page.open = false;
                                 rows = IlionTheme::Tiles::page.index;
                             });
                };
                count("##iFgProbe", interfaceRows, [&]() { RenderFgUiAndAdvanced(ctx); });
                count("##iFgProbeOptions", optionRows, GeneratorOptions);
            }
            const bool joined = interfaceRows <= 3;
            // What the plugin of the generator brings: beside the options, behind its own bar in Compact
            const bool replacing = config->FGNvngxReplacement.value_or_default() == FGNvngxReplacement::XeMfgXmx;
            pluginTabsCounting = true;
            pluginTabsShown = 0;
            if (replacing)
                DrawPluginTabs(true);
            DrawPluginTabs(false);
            pluginTabsCounting = false;
            const bool plugin = pluginTabsShown > 0;
            const char* its = Lx("Settings of its plugin", "Ajustes de su plugin", "Ajustes do seu plugin", "Настройки плагина");
            // Only the bars with something behind: this generator's options, the game's interface, the plugin's settings (in the
            // whole window these go beside the options, and have the bar when there are none)
            enum class Behind { Options, Interface, Plugin };
            std::vector<const char*> bars;
            std::vector<Behind> behind;
            if (optionRows > 0)
                bars.push_back(Lx("Options of the generator", "Opciones del generador", "Opções do gerador", "Настройки генератора")), behind.push_back(Behind::Options);
            if (!joined)
                bars.push_back(Lx("Interface and advanced", "Interfaz del juego y avanzado", "Interface do jogo e avançado", "Интерфейс игры и другое")), behind.push_back(Behind::Interface);
            if (plugin && (narrow || optionRows == 0))
                bars.push_back(its), behind.push_back(Behind::Plugin);
            const int open = bars.empty() ? -1 : Bars(p, q, optionRows > 0 ? "fg" : "fg2", bars);
            if (open >= 0)
            {
                // Only what the page above doesn't have; what is happening stays at the right
                const ImVec2 a(p.x, body), b(narrow ? q.x : column(1) + width, above.y);
                const auto pluginBox = [&](ImVec2 from, ImVec2 to)
                {
                    FlowBox("##iFgPlugin", from, to, its,
                            [&]()
                            {
                                if (replacing)
                                    DrawPluginTabs(true);
                                DrawPluginTabs(false);
                            });
                };
                if (behind[open] == Behind::Options)
                {
                    SheetPage("##iFgOptions", a, b, Lx("Options of the generator", "Opciones del generador", "Opções do gerador", "Настройки генератора"),
                              Lx("This generator has no options of its own", "Este generador no tiene opciones propias", "Este gerador não tem opções próprias", "У этого генератора нет своих настроек"),
                              GeneratorOptions, narrow ? 2 : 0);
                    if (plugin && !narrow)
                    {
                        pluginBox(ImVec2(column(2), body), above);
                        return true;
                    }
                }
                else if (behind[open] == Behind::Plugin)
                    pluginBox(a, b);
                else
                    SheetPage("##iFgAll", a, b, Lx("Game's interface and advanced", "Interfaz del juego y avanzado", "Interface do jogo e avançado", "Интерфейс игры и расширенные"),
                              Lx("With this input and generator there is nothing to set here", "Con esta entrada y este generador no hay nada que ajustar aquí",
                                 "Com esta entrada e este gerador não há nada para ajustar aqui", "С этим входом и генератором здесь нечего настраивать"),
                              [&]() { RenderFgUiAndAdvanced(ctx); });
                if (!narrow)
                    FactBox(ImVec2(column(2), body), above, Lx("State", "Estado", "Estado", "Состояние"), FgLines(true));
                return true;
            }

            const float bottom = bars.empty() ? q.y : above.y; // without bars the page goes down to the end

            // What can't wait: a change that needs a restart, or the driver's Anti-Lag
            const bool restart = FgNeedsRestart();
            const bool amd = IdentifyGpu::getPrimaryGpu().vendorId == VendorId::AMD;
            const float foot_ = restart || amd ? 26.f : 0.f;
            if (foot_ > 0.f)
            {
                const char* text = restart ? Lx("The change is applied when you save and restart the game.", "El cambio se aplica al guardar y reiniciar el juego.",
                                                "A mudança se aplica ao salvar e reiniciar o jogo.", "Изменение применится после сохранения и перезапуска игры.")
                                           : Lx("Leave AMD Anti-Lag off in Adrenalin: with Frame Generation it can cause stutter.",
                                                "Deja AMD Anti-Lag apagado en Adrenalin: con Frame Generation puede provocar tirones.",
                                                "Deixe o AMD Anti-Lag desligado no Adrenalin: com Frame Generation pode causar travamentos.",
                                                "Отключите AMD Anti-Lag в Adrenalin: с генерацией кадров возможны рывки.");
                LedAt(dl, ImVec2(p.x + 8.f, bottom - 9.f), 4.5f, restart ? Led::Orange : Led::Yellow);
                const float size = IlionTheme::Tiles::FitSize(fUi, U(16.f), U(12.f), U(q.x - p.x - 30.f) / IlionTheme::letter, text) / U(1.f);
                Text(fUi, size, ImVec2(p.x + 24.f, bottom - 9.f - size * 0.5f), restart ? pal::Orange : pal::Text2, text);
            }
            const ImVec2 last(q.x, bottom - foot_), low(q.x, last.y - (narrow ? 176.f + gapI : 0.f)); // in Compact the state goes under the screens

            // The two screens and what is really happening
            PushContentStyle();
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
            if (BeginArea("##iFgScreens", ImVec2(p.x, body), ImVec2(column(1) + width, low.y)))
            {
                const float tall = low.y - body, letter = std::floor(U(Fs((std::min)({ 18.f, tall / 15.5f, width / 25.f }))));
                ImGui::PushFont(fUi, letter);
                DrawFgInstruments(GatherFgCrt(state), P(p.x, body), true, ImVec2(std::floor(U(width)), std::floor(U(tall))), U(gapI));
                ImGui::PopFont();
            }
            ImGui::EndChild();
            ImGui::PopStyleVar();
            PopContentStyle();
            FactBox(narrow ? ImVec2(p.x, low.y + gapI) : ImVec2(column(2), body), last, Lx("State", "Estado", "Estado", "Состояние"), FgLines(true), narrow ? 2 : 1);
            return true;
        }

        if (is("Latency & FPS"))
        {
            const float body = p.y + (narrow ? 84.f : boxH) * 2.f + gapI * 2.f;
            TilePage("##iLat", p, ImVec2(q.x, body - gapI),
                     [&]()
                     {
                         LatencyModeBlock();
                         IlionTheme::Tiles::Only({ "##llInput" });
                         RenderLowLatencySettings(ctx);
                         IlionTheme::Tiles::Only({ "##llOutput" });
                         RenderLowLatencySettings(ctx);
                         IlionTheme::Tiles::Only({ "##llForceState" });
                         RenderLowLatencySettings(ctx);
                         IlionTheme::Tiles::Only({});
                         VsyncBlock();
                         LimitBlock();
                     },
                     3);
            const int open = Bars(p, q, "latency",
                                  { Lx("VRR screen, limit and V-Sync", "Pantalla VRR, límite y V-Sync", "Tela VRR, limite e V-Sync", "VRR-экран, лимит и V-Sync"),
                                    Lx("Low latency: report and diagnosis", "Baja latencia: informe y diagnóstico", "Baixa latência: relatório e diagnóstico", "Низкая задержка: отчёт и диагностика") });
            if (open >= 0)
            {
                if (open == 0)
                {
                    // What the blocks above don't have: the cap of the screen, who limits, the interval
                    PanelPage("##iLatPace", ImVec2(p.x, body), above,
                              [&]()
                              {
                                  auto& page = IlionTheme::Tiles::page;
                                  const auto alias = page.alias;
                                  page.alias["Refresh Rate"] = Lx("Refresh rate (Hz)", "Refresco (Hz)", "Atualização (Hz)", "Частота (Гц)");
                                  page.alias["Set as FPS Limit"] = Lx("Use it", "Usarlo", "Usá-lo", "Применить");
                                  page.alias["Reset Limit"] = Lx("Take it off", "Quitarlo", "Tirá-lo", "Убрать");
                                  page.alias["Reset##10"] = Lx("Back to the game's", "Volver al del juego", "Voltar ao do jogo", "Как в игре");
                                  page.open = true;
                                  page.panel = 0;
                                  IlionTheme::Tiles::Only({ "Refresh Rate" });
                                  RenderFramerateSettings(ctx);
                                  IlionTheme::Tiles::Explain(Lx("The one of your screen, to work out its cap", "El de tu pantalla, para calcular su tope", "A da sua tela, para calcular o limite", "Вашего экрана, чтобы рассчитать предел"));
                                  IlionTheme::Tiles::Only({});
                                  IlionTheme::Tiles::Fact(Lx("Its cap", "Su tope", "O seu limite", "Предел"), refreshRate > 0 ? StrFmt("%.1f FPS", std::round(10000.f / (1000.f / (float) refreshRate + 0.3f)) / 10.f).c_str() : "-", IlionTheme::InfoCyan);
                                  IlionTheme::Tiles::Explain(Lx("Just under the screen: no tearing and no V-Sync wait", "Justo por debajo de la pantalla: sin cortes ni espera de V-Sync", "Logo abaixo da tela: sem cortes nem espera do V-Sync", "Чуть ниже частоты экрана: без разрывов и ожидания V-Sync"));
                                  IlionTheme::Tiles::Only({ "Set as FPS Limit" });
                                  RenderFramerateSettings(ctx);
                                  page.panel = 1;
                                  IlionTheme::Tiles::Only({});
                                  IlionTheme::Tiles::Fact(Lx("Who limits", "Quién limita", "Quem limita", "Кто ограничивает"), framerateMethod.empty() ? "-" : framerateMethod.c_str(), pal::Text);
                                  IlionTheme::Tiles::Explain(Lx("Reflex or the low latency in use when they can; if not, ILION's own", "Reflex o la baja latencia en uso si pueden; si no, el limitador propio",
                                                                "Reflex ou a baixa latência em uso se puderem; se não, o limitador próprio", "Reflex или текущая низкая задержка, иначе собственный ограничитель"));
                                  const float limit = config->FramerateLimit.value_or_default();
                                  IlionTheme::Tiles::Fact(Lx("Limit now", "Límite ahora", "Limite agora", "Лимит сейчас"), limit > 0.5f ? StrFmt("%.1f FPS", limit).c_str() : Lx("None", "Sin límite", "Sem limite", "Нет"), limit > 0.5f ? pal::Text : pal::Text2);
                                  IlionTheme::Tiles::Explain(Lx("The one of the slider above", "El de la barra de arriba", "O da barra acima", "Значение ползунка выше"));
                                  IlionTheme::Tiles::Only({ "Reset Limit" });
                                  RenderFramerateSettings(ctx);
                                  IlionTheme::Tiles::Only({});
                                  page.panel = 2;
                                  IlionTheme::Tiles::Never({ "V-Sync On", "V-Sync Off" }); // Game, On and Off are above
                                  RenderVsyncSettings(ctx);
                                  IlionTheme::Tiles::Never({});
                                  if (state.vkGamePresentMode >= 0 && state.swapchainApi == Vulkan)
                                      IlionTheme::Tiles::Fact(Lx("Game's mode", "Modo del juego", "Modo do jogo", "Режим игры"), VulkanHooks::PresentModeName(state.vkGamePresentMode), pal::Text);
                                  page.open = false;
                                  page.alias = alias;
                              },
                              { Lx("VRR screen (FreeSync, G-Sync)", "Pantalla VRR (FreeSync, G-Sync)", "Tela VRR (FreeSync, G-Sync)", "VRR-экран (FreeSync, G-Sync)"), Lx("FPS limit", "Límite de FPS", "Limite de FPS", "Лимит FPS"), "V-Sync" });
                    return true;
                }
                LatencyReport report;
                latencyReportOut = &report;
                latencyReportOnly = true;
                RenderIntelligentLatency(ctx);
                latencyReportOnly = false;
                latencyReportOut = nullptr;
                const char* yes = Tr("yes");
                const char* no = Tr("no");
                const auto vendor = IdentifyGpu::getPrimaryGpu().vendorId;
                const auto cell = [&](int n) { return std::pair { ImVec2(column(n), body), ImVec2(column(n) + width, above.y) }; };
                std::vector<FactLine> first { { Tr("Technology"), report.name, pal::Text, report.running ? Led::Green : report.enabled ? Led::Yellow : Led::Off },
                                              { Tr("State"), report.status, report.colour, Led::Off },
                                              { Tr("Game"), report.request, pal::Text, Led::Off } };
                FactBox(cell(0).first, ImVec2(cell(0).second.x, body + (above.y - body) * 0.56f), Lx("What runs", "Qué funciona", "O que funciona", "Что работает"), first);
                {
                    // Why it was chosen and what to do about it, in whole sentences
                    const ImVec2 a(column(0), body + (above.y - body) * 0.56f + gapI), b(column(0) + width, above.y);
                    IlionTheme::Tiles::Frame(dl, P(a), P(b), Lx("Why", "Por qué", "Por quê", "Почему"));
                    if (report.reason.empty())
                        report.reason = config->LowLatencyOutput.has_value() ? Tr("Chosen as the low latency output") : Tr("General fallback: the GPU has no low latency of its own for this API");
                    const std::string why = report.note.empty() ? report.reason : report.note + ". " + report.reason;
                    const float wide = b.x - a.x - 30.f, room = b.y - a.y - 36.f - 16.f;
                    const std::string text = IlionTheme::Tiles::FitLines(fUi, U(Fs(16.f)), U(wide), U(room), why.empty() ? "-" : why);
                    dl->AddText(fUi, U(Fs(16.f)), P(a.x + 15.f, a.y + 46.f), Col(report.note.empty() ? pal::Text2 : pal::Yellow), text.c_str(), nullptr, U(wide));
                }
                auto third = cell(2);
                FactBox(cell(1).first, narrow ? ImVec2(q.x, body + (above.y - body) * 0.56f) : cell(1).second, Tr("Diagnostics"),
                        { { "GPU", vendor == VendorId::AMD ? "AMD" : vendor == VendorId::Nvidia ? "NVIDIA" : vendor == VendorId::Intel ? "Intel" : "?", pal::Text, Led::Off },
                          { "API", IlionLatency::SwapchainApiName(state.swapchainApi), pal::Text, Led::Off },
                          { Lx("Low latency on", "Baja latencia activa", "Baixa latência ativa", "Низкая задержка"), report.enabled ? yes : no, pal::Text, report.enabled ? Led::Green : Led::Off },
                          { Lx("Reflex frame", "Fotograma de Reflex", "Quadro do Reflex", "Кадр Reflex"), StrFmt("%llu (%s)", (unsigned long long) state.reflexFrameId, report.moving ? Tr("moving") : Tr("still")), pal::Text, report.moving ? Led::Green : Led::Off },
                          { Lx("More than one generated", "Más de uno generado", "Mais de um gerado", "Больше одного сгенерированного"), report.mfg ? yes : no, pal::Text, Led::Off } });
                if (narrow)
                    third.first = ImVec2(column(1), body + (above.y - body) * 0.56f + gapI), third.second = above;
                FactBox(third.first, third.second, Lx("What Automatic would choose", "Qué elegiría Automático", "O que o Automático escolheria", "Что выберет автоматика"),
                        { { "DX12, AMD", "Anti-Lag 2", pal::Text, Led::Off },
                          { "DX12, Intel", "XeLL", pal::Text, Led::Off },
                          { "DX11, AMD", "Anti-Lag 2", pal::Text, Led::Off },
                          { "Vulkan, AMD", "AntiLag Vk", pal::Text, Led::Off },
                          { "NVIDIA", "Reflex", pal::Text, Led::Off },
                          { Lx("With XeFG", "Con XeFG", "Com XeFG", "С XeFG"), "XeLL", pal::Text, Led::Off },
                          { Lx("The rest", "El resto", "O resto", "Остальное"), "LatencyFleX", pal::Text, Led::Off } });
                return true;
            }
            const float split = narrow ? above.y - 128.f - gapI : above.y; // in Compact the state goes under the other two
            {
                // The two measures there are, large, each with what it counts
                const ImVec2 u(column(0), body), v(column(0) + width, split);
                IlionTheme::Tiles::Frame(dl, P(u), P(v), Lx("Meters", "Medidores", "Medidores", "Измерители"));
                IlionLatency::MenuWants();
                const auto latency = IlionLatency::Get(LatencyReducerId());
                const bool valid = state.swapchainApi == DX12 && latency.valid && latency.system >= 0.0;
                static double lastPoll = 0.0, reflexMs = -1.0;
                if (lastPoll <= 0.001 || lastPoll + 500.0 < ctx.now)
                {
                    reflexMs = -1.0;
                    static TimingData timing {};
                    if (InputCommon::get_timing_data(timing) && timing.timeRange.has_value() && timing.timeRange.value().length > 0)
                        reflexMs = (double) timing.timeRange.value().length / 1000.0;
                    lastPoll = ctx.now;
                }
                const float head = IlionTheme::Tiles::frameHead, half = (v.y - u.y - head) * 0.5f;
                const auto meter = [&](int n, const char* name, const char* what, double ms, const ImVec4& tone)
                {
                    const float middle = u.y + head + half * (n + 0.5f);
                    const std::string figure = ms >= 0.0 ? StrFmt("%.1f ms", ms) : std::string("-");
                    Text(fUi, 34.f, ImVec2(v.x - 15.f - Measure(fUi, 34.f, figure.c_str()).x, middle - 18.f), ms >= 0.0 ? tone : pal::Text2, figure.c_str());
                    Text(fUi, 18.f, ImVec2(u.x + 15.f, middle - 21.f), pal::Text, name);
                    const float room = v.x - u.x - 45.f - Measure(fUi, 34.f, "000.0 ms").x, size = IlionTheme::Tiles::FitSize(fUi, U(15.f), U(11.f), U(room) / IlionTheme::letter, what) / U(1.f);
                    Text(fUi, size, ImVec2(u.x + 15.f, middle + 4.f), pal::Text2, what);
                    if (n > 0)
                        dl->AddLine(P(u.x + 15.f, middle - half * 0.5f), P(v.x - 15.f, middle - half * 0.5f), Col(pal::Line), 1.f);
                };
                meter(0, Lx("ILION latency", "Latencia ILION", "Latência ILION", "Задержка ILION"),
                      latency.onScreen ? Lx("estimated, until the screen", "estimada, hasta la pantalla", "estimada, até a tela", "оценка, до экрана")
                                       : Lx("estimated, until the GPU ends", "estimada, hasta que acaba la GPU", "estimada, até o fim da GPU", "оценка, до конца GPU"),
                      valid ? latency.system : -1.0, IlionTheme::LatencyLevel(latency.system));
                meter(1, "Reflex timings", Lx("frame markers (CPU)", "marcas del fotograma (CPU)", "marcas do quadro (CPU)", "метки кадра (CPU)"), reflexMs, ImVec4(0.25f, 0.70f, 1.00f, 1.0f));
            }
            {
                const auto mode = IlionLatency::Current();
                const auto output = InputCommon::active_output();
                const bool used = output != LowLatencyMode::None, reducing = used && InputCommon::low_latency_on();
                const auto status = IlionRegulator::CurrentState();
                using St = IlionRegulator::Status;
                const float limit = config->FramerateLimit.value_or_default();
                const char* modes[] = { Tr("Automatic"), Tr("Manual"), Tr("Off") };
                const auto forced = config->FN_ForceReflex.value_or_default();
                FactBox(narrow ? ImVec2(p.x, split + gapI) : ImVec2(column(1), body), narrow ? above : ImVec2(column(1) + width, above.y), Lx("State", "Estado", "Estado", "Состояние"),
                        { { Lx("Intelligent activation", "Activación inteligente", "Ativação inteligente", "Умная активация"), modes[std::clamp((int) mode, 0, 2)], pal::Text,
                            (int) mode == 2 ? Led::Off : mode == IlionLatency::Manual ? Led::Yellow : Led::Green },
                          { Lx("Method in use", "Método en uso", "Método em uso", "Метод"),
                            IlionLatency::TechText(output),
                            pal::Text, reducing ? Led::Green : used ? Led::Yellow : Led::Off },
                          { Lx("Asked by", "La pide", "Pedida por", "Запрос"),
                            forced == ForceReflex::InGame ? Lx("the game", "el juego", "o jogo", "игра") : forced == ForceReflex::ForceEnable ? Lx("forced on", "forzada", "forçada", "принудительно вкл.") : Lx("forced off", "forzada a no", "forçada a não", "принудительно выкл."),
                            pal::Text, Led::Off },
                          { Lx("Regulator", "Regulador", "Regulador", "Регулятор"),
                            status == St::Off               ? std::string(IlionTheme::Tiles::offOn[0])
                            : status == St::Active          ? StrFmt(Lx("waits %.1f ms", "espera %.1f ms", "espera %.1f ms", "ждёт %.1f мс"), IlionRegulator::MeanWaitMs())
                            : status == St::FrameGeneration ? std::string(Lx("paused by Frame Gen", "en pausa por Frame Gen", "em pausa por Frame Gen", "пауза: Frame Gen"))
                            : status == St::LowLatency      ? std::string(Lx("paused: not needed", "en pausa: no hace falta", "em pausa: não precisa", "пауза: не нужен"))
                            : status == St::NotSupported    ? std::string(Lx("not possible here", "aquí no se puede", "não é possível aqui", "здесь нельзя"))
                            : status == St::Failed          ? std::string(Lx("failed", "falló", "falhou", "ошибка"))
                                                            : std::string(Lx("waiting for frames", "esperando fotogramas", "aguardando quadros", "ждёт кадры")),
                            pal::Text, status == St::Active ? Led::Green : status == St::Off || status == St::NoFrames ? Led::Off : status == St::Failed ? Led::Red : status == St::NotSupported ? Led::Orange : Led::Yellow },
                          { Lx("FPS limit", "Límite de FPS", "Limite de FPS", "Лимит FPS"), limit > 0.5f ? StrFmt("%.0f", limit) : std::string(Lx("None", "Sin límite", "Sem limite", "Нет")), pal::Text, limit > 0.5f ? Led::Green : Led::Off },
                          { "V-Sync", !config->ForceVsync.has_value() ? Lx("as the game sets it", "como lo pone el juego", "como o jogo define", "как в игре")
                                      : config->ForceVsync.value()   ? Lx("forced on", "forzado", "forçado", "принудительно вкл.")
                                                                     : Lx("forced off", "forzado a no", "forçado a não", "принудительно выкл."), pal::Text, Led::Off } }, narrow ? 2 : 1);
            }
            RegulatorPanel(ImVec2(column(narrow ? 1 : 2), body), ImVec2(q.x, split));
            return true;
        }

        if (is("Image"))
        {
            if (narrow)
                PanelPage("##iImage", p, q, PictureTiles, { Lx("Colour and sharpness", "Color y nitidez", "Cor e nitidez", "Цвет и резкость"), Lx("Textures", "Texturas", "Texturas", "Текстуры") });
            else
            PanelPage("##iImage", p, q, PictureTiles,
                      { Lx("Colour", "Color", "Cor", "Цвет"), Lx("Sharpness and detail", "Nitidez y detalle", "Nitidez e detalhe", "Резкость и детали"), Lx("Textures", "Texturas", "Texturas", "Текстуры") });
            return true;
        }
        // The settings above and, in a strip under them, what the technology is doing
        const float strip = narrow ? 156.f : 112.f, settled = q.y - strip - gapI;
        if (is("Neural Rendering"))
        {
            const char* const nrEngine = Lx("Engine, stability and speed", "Motor, estabilidad y rendimiento", "Motor, estabilidade e desempenho", "Движок, стабильность, скорость");
            const char* const nrLook = Lx("Look", "Aspecto", "Aspecto", "Вид");
            const auto draw = [&]()
            {
                auto& order = IlionTheme::Tiles::page.byOrder;
                order = { 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2 };
                if (narrow)
                    std::replace(order.begin(), order.end(), 2, 0);
                RenderNeuralRendering(ctx);
                order.clear();
            };
            if (narrow)
                PanelPage("##iNr", p, ImVec2(q.x, settled), draw, { nrEngine, nrLook });
            else
                PanelPage("##iNr", p, ImVec2(q.x, settled), draw,
                          { Lx("Engine", "Motor", "Motor", "Движок"), nrLook, Lx("Stability and speed", "Estabilidad y rendimiento", "Estabilidade e desempenho", "Стабильность и скорость") });
            auto lines = FactsOf([&]() { HiddenDraw([&]() { RenderNeuralRendering(ctx); }); });
            lines.insert(lines.begin(), { Lx("Now", "Ahora", "Agora", "Сейчас"), nrLine.second, pal::Text,
                                          DlssNr::Mochi::RecentlyActive() ? Led::Green : config->DlssNrEnabled.value_or_default() ? Led::Yellow : Led::Off });
            if (const int vk = config->MochiToggleKey.value_or_default(); vk > 0)
                lines.push_back({ Lx("Key", "Tecla", "Tecla", "Клавиша"), NrToggleKeyName(vk), pal::Text, Led::Off });
            FactBox(ImVec2(p.x, settled + gapI), q, Lx("State", "Estado", "Estado", "Состояние"), lines, narrow ? 2 : lines.size() > 8 ? 4 : 3);
            return true;
        }
        if (is("Ray Reconstruction") && !IlionOpenRr::Get().install.loaded)
        {
            // What it is and how it gets here, beside what it needs
            const float half = (q.y - p.y - gapI) * 0.5f;
            FlowBox("##iRrWhat", p, ImVec2(column(0) + width, p.y + half), "Ray Reconstruction", [&]() { RenderRayReconstructionTab(ctx); });
            FlowBox("##iRrHow", ImVec2(p.x, p.y + half + gapI), ImVec2(column(0) + width, q.y), Lx("How to have it", "Cómo tenerlo", "Como tê-lo", "Как установить"),
                    [&]()
                    {
                        for (const char* step : { Lx("1.  Close the game", "1.  Cierra el juego", "1.  Feche o jogo", "1.  Закройте игру"),
                                                  Lx("2.  Open ILION Setup and go to Add mods", "2.  Abre ILION Setup y entra en Añadir mods", "2.  Abra o ILION Setup e entre em Adicionar mods", "2.  Откройте ILION Setup, раздел «Добавить моды»"),
                                                  Lx("3.  Add OpenRR to this game", "3.  Añade OpenRR a este juego", "3.  Adicione o OpenRR a este jogo", "3.  Добавьте OpenRR в эту игру"),
                                                  Lx("4.  Start the game with Ray Reconstruction on", "4.  Arranca el juego con Ray Reconstruction activado", "4.  Inicie o jogo com Ray Reconstruction ligado", "4.  Запустите игру с включённым Ray Reconstruction") })
                        {
                            WrappedText(pal::Text, step);
                            ImGui::Spacing();
                            ImGui::Spacing();
                        }
                    });
            FactBox(ImVec2(column(1), p.y), q, Lx("What it needs", "Lo que necesita", "O que precisa", "Что нужно"), FactsOf([&]() { HiddenDraw([&]() { RenderRayReconstructionTab(ctx); }); }));
            return true;
        }

        if (is("Ray Reconstruction"))
        {
            PanelPage("##iRr", p, ImVec2(q.x, settled), RayTiles,
                      { "Ray Reconstruction", Lx("Guides of the game", "Guías del juego", "Guias do jogo", "Данные игры"), Lx("Mask", "Máscara", "Máscara", "Маска") });
            auto lines = FactsOf([&]() { HiddenDraw([&]() { RenderRayReconstructionTab(ctx); }); });
            FactBox(ImVec2(p.x, settled + gapI), q, Lx("State", "Estado", "Estado", "Состояние"), lines, lines.size() > 6 ? 3 : 2);
            return true;
        }
        if (is("External FG"))
        {
            const int open = Bars(p, q, "external", { Lx("Check: state, folder and facts of the program", "Comprobación: estado, carpeta y datos del programa", "Verificação: estado, pasta e dados do programa", "Проверка: состояние, папка и сведения о программе") });
            // Five rows above and four (six in Compact) under them, all as tall
            const float rowsUp = 5.f, rowsDown = narrow ? 6.f : 4.f, each = (above.y - p.y - gapI - 80.f) / (rowsUp + rowsDown), middle = p.y + 40.f + each * rowsUp + gapI;
            if (!(narrow && open == 0))
                PanelPage("##iExternal", p, ImVec2(q.x, middle - gapI), ExternalTiles, { "MFG Super Motion", "AMD AFMF" });
            const auto rest = [&](const char* id, ImVec2 u, ImVec2 v, const char* title, bool check, int columns)
            {
                SheetPage(id, u, v, title, "-",
                          [&]()
                          {
                              auto& page = IlionTheme::Tiles::page;
                              externalFgRest = true;
                              page.warningsOnly = true;
                              if (check)
                                  IlionTheme::Tiles::Only({ "Paste##ExtFg", "Search again##ExtFg", "FPS counter of the program##ExtFg" });
                              else
                                  IlionTheme::Tiles::Never({ "Start##ExtFg", "Stop##ExtFg", "Generator##ExtFg", "Multiplier##ExtFg", "Kind of game##ExtFg", "##ExtFgTileLimit", "Generated frame size (%)##ExtFg",
                                                             "Limit shown FPS##ExtFg", "Shown FPS##ExtFgLimit", "Paste##ExtFg", "Search again##ExtFg", "FPS counter of the program##ExtFg" });
                              page.alias["SMFG motion search##ExtFg"] = Lx("Motion search", "Búsqueda", "Busca", "Поиск");
                              page.alias["Motion source##ExtFg"] = Lx("Motion", "Movimiento", "Movimento", "Движение");
                              page.alias["Adaptive Motion Learning##ExtFg"] = Lx("Learns the motion", "Aprende el movimiento", "Aprende o movimento", "Учится движению");
                              page.alias["No generated frames in very fast motion##ExtFg"] = Lx("Pause in fast turns", "Pausa en giros rápidos", "Pausa em giros rápidos", "Пауза при резких поворотах");
                              page.alias["Limit to refresh rate##ExtFg"] = Lx("Limit to the screen", "Límite de la pantalla", "Limite da tela", "Предел экрана");
                              page.alias["Realtime GPU priority##ExtFg"] = Lx("GPU priority", "Prioridad de GPU", "Prioridade da GPU", "Приоритет GPU");
                              page.alias["Paste##ExtFg"] = Lx("Folder", "Carpeta", "Pasta", "Папка");
                              page.alias["Search again##ExtFg"] = Lx("Find it", "Buscarlo", "Buscá-lo", "Найти");
                              page.alias["FPS counter of the program##ExtFg"] = Lx("Its FPS counter", "Su contador de FPS", "O seu contador de FPS", "Счётчик FPS");
                              RenderExternalFgTab(ctx);
                              IlionTheme::Tiles::Only({});
                              IlionTheme::Tiles::Never({});
                              page.warningsOnly = false;
                              externalFgRest = false;
                          },
                          columns);
            };
            if (open != 0)
            {
                rest("##iExternalRest", ImVec2(p.x, middle), above, Lx("MFG Super Motion: pacing and capture", "MFG Super Motion: ritmo y captura", "MFG Super Motion: ritmo e captura", "MFG Super Motion: ритм и захват"), false, narrow ? 2 : 3);
                return true;
            }

            // The state of the program, where it is and what to know of it
            auto& shared = ExternalFg();
            const auto status = ExternalFgEngine().GetStatus();
            const bool searching = !shared.finder.Done();
            const std::string path = searching ? std::string() : wstring_to_string(shared.finder.Result().wstring());
            const auto afmf = Afmf().Get();
            const auto fg = state.CurrentFG();
            const bool own = fg != nullptr && fg->IsActive() && !fg->IsPaused(), driver = afmf.phase == 2 && afmf.enabled;
            const char* off = IlionTheme::Tiles::offOn[0];
            const char* turnOff = Lx("on: turn it off first", "activo: apágalo antes", "ligado: desligue antes", "включён: сначала выключите");
            const std::vector<FactLine> facts {
                { Lx("Program", "Programa", "Programa", "Программа"), searching ? Lx("looking for it", "buscándolo", "procurando", "поиск") : path.empty() ? Lx("not found", "no encontrado", "não encontrado", "не найдена") : Lx("found", "encontrado", "encontrado", "найдена"),
                  path.empty() ? pal::Text2 : pal::Text, searching ? Led::Yellow : path.empty() ? Led::Orange : Led::Green },
                { Lx("State", "Estado", "Estado", "Состояние"), !status.error.empty() ? status.error : status.running ? Lx("working", "funcionando", "funcionando", "работает") : Lx("stopped", "parado", "parado", "остановлена"),
                  !status.error.empty() ? pal::Red : status.running ? pal::Text : pal::Text2, !status.error.empty() ? Led::Red : status.running ? Led::Green : Led::Off },
                { Lx("Real and on screen", "Reales y en pantalla", "Reais e na tela", "Реальные и на экране"), status.running && status.baseFps > 0.0 ? StrFmt("%.0f  ->  %.0f FPS", status.baseFps, status.outputFps) : std::string("-"), pal::Text, Led::Off },
                { "AMD AFMF", StrFmt("%s  (%s)", driver ? turnOff : off, IlionAfmf::ToggleHotkeyText().c_str()), driver ? pal::Yellow : pal::Text2, driver ? Led::Yellow : Led::Off },
                { Lx("ILION's Frame Generation", "Frame Generation de ILION", "Frame Generation do ILION", "Frame Generation ILION"), own ? turnOff : off, own ? pal::Yellow : pal::Text2, own ? Led::Yellow : Led::Off },
                { Lx("File", "Archivo", "Arquivo", "Файл"), path.empty() ? std::string("-") : path, pal::Text2, Led::Off, path } };
            const auto know = [&]()
            {
                for (const char* text : { Lx("It draws over the game from outside. Use only one frame generation at a time.", "Dibuja sobre el juego desde fuera. Usa solo una generación de fotogramas a la vez.", "Desenha sobre o jogo por fora. Use só uma geração de quadros por vez.", "Рисует поверх игры. Используйте только одну генерацию кадров."),
                                          Lx("The generator and the window change when it starts again.", "El generador y la ventana cambian al volver a iniciarlo.", "O gerador e a janela mudam ao iniciar de novo.", "Генератор и окно меняются после нового запуска."),
                                          Lx("Free program by NODIX TECH that you install; ILION doesn't include it.", "Programa gratuito de NODIX TECH que instalas tú; ILION no lo incluye.", "Programa gratuito da NODIX TECH que você instala; o ILION não o inclui.", "Бесплатная программа NODIX TECH, её ставите вы; в ILION она не входит.") })
                    WrappedText(pal::Text2, text);
                if (ImGui::IsWindowHovered())
                    WrappedTooltip("%s", Tr("Free program by NODIX TECH, installed by you (github.com/NODIX-TECH/MFG-SUPER-MOTION). ILION does not include it: it starts its engine and sends it your settings. SMFG works on any card; DLSS MFG needs NVIDIA RTX."));
            };
            const char* titles[] = { Lx("Check", "Comprobación", "Verificação", "Проверка"), Lx("Program", "Programa", "Programa", "Программа"), Lx("Good to know", "Conviene saber", "Convém saber", "Полезно знать") };
            if (narrow)
            {
                const float cut = above.y - 132.f - gapI, half = p.x + (q.x - p.x - gapI) * 0.5f;
                FactBox(p, ImVec2(half, cut), titles[0], facts);
                rest("##iExternalCheck", ImVec2(half + gapI, p.y), ImVec2(q.x, cut), titles[1], true, 1);
                FlowBox("##iExternalKnow", ImVec2(p.x, cut + gapI), above, titles[2], know);
                return true;
            }
            FactBox(ImVec2(column(0), middle), ImVec2(column(0) + width, above.y), titles[0], facts);
            rest("##iExternalCheck", ImVec2(column(1), middle), ImVec2(column(1) + width, above.y), titles[1], true, 1);
            FlowBox("##iExternalKnow", ImVec2(column(2), middle), above, titles[2], know);
            return true;
        }
        if (is("Anti-Ghosting"))
        {
            // What the upscaler can correct, and the two technologies with something of their own: their controls while
            // they are in use, else what each one is for and what it needs
            const float middle = p.y + (q.y - p.y) * (narrow ? 0.50f : 0.46f);
            SheetPage("##iGhostUp", p, ImVec2(q.x, middle - gapI), Lx("Trails of the upscaler", "Estelas del escalador", "Rastros do upscaler", "Шлейфы апскейлера"), "-",
                      [&]()
                      {
                          const int before = IlionTheme::Tiles::page.index;
                          RenderInitFlagsSettings(ctx);
                          if (IlionTheme::Tiles::page.index == before)
                          {
                              IlionTheme::Tiles::Name(Lx("Corrections", "Correcciones", "Correções", "Исправления"));
                              TileUnavailable(Lx("Needs an active upscaler", "Con un escalador activo", "Com um upscaler ativo", "Нужен активный апскейлер"));
                          }
                          IlionTheme::Tiles::Fact(Lx("Upscaler", "Escalador", "Upscaler", "Апскейлер"), upscalerOn || upscalerIdle ? UpscalerLabel(feature).c_str() : Tr("None"), upscalerOn ? IlionTheme::InfoGold : pal::Text2);
                          IlionTheme::Tiles::Explain(Lx("Most trails behind what moves come from it", "La mayoría de las estelas detrás de lo que se mueve vienen de él", "A maioria dos rastros atrás do que se move vem dele", "Большинство шлейфов за движением — от него"));
                          IlionTheme::Tiles::Name(Lx("Presets", "Preajustes", "Predefinições", "Пресеты"));
                          if (IlionTheme::Button(TrL("Open Upscaling##AntiGhosting")))
                              requestedMenuTab = "Upscaling";
                          IlionTheme::Tiles::Explain(Lx("Changing them is what helps the most", "Cambiarlos es lo que más ayuda", "Mudá-los é o que mais ajuda", "Их смена помогает больше всего"));
                      },
                      narrow ? 2 : 4);
            const float half = (q.x - p.x - gapI) * 0.5f;
            FgLines(false); // the words of what is chosen now
            const char* names[] = { Lx("Corrects", "Corrige", "Corrige", "Исправляет"), Lx("Needs", "Necesita", "Precisa de", "Нужно"), Lx("Now", "Ahora", "Agora", "Сейчас"), Lx("Remember", "Ten en cuenta", "Lembre-se", "Учтите") };
            const auto group = [&](const char* id, float x, const char* title, bool used, const auto& draw, const char* corrects, const char* needs, const char* remember)
            {
                const ImVec2 u(x, middle), v(x + half, q.y);
                if (used)
                    SheetPage(id, u, v, title, "-", draw, narrow ? 1 : 2);
                else
                    FactBox(u, v, title, { { names[0], corrects, pal::Text, Led::Off }, { names[1], needs, pal::Text, Led::Off }, { names[2], fgWords.chosen, pal::Text2, Led::Yellow }, { names[3], remember, pal::Text2, Led::Off } });
            };
            static bool hud = false, enabler = false;
            HiddenDraw([&]() { hud = RenderOptiFgHudFix(ctx); });
            HiddenDraw([&]() { enabler = RenderDispatchFlags(ctx); });
            group("##iGhostHud", p.x, Lx("HUD with Frame Generation", "HUD con Frame Generation", "HUD com Frame Generation", "HUD с Frame Generation"), hud, [&]() { RenderOptiFgHudFix(ctx); },
                  Lx("a HUD that shakes or doubles", "el HUD que tiembla o se duplica", "o HUD que treme ou duplica", "дрожание и двоение HUD"),
                  Lx("the OptiFG input", "la entrada OptiFG", "a entrada OptiFG", "вход OptiFG"),
                  Lx("it can close the game", "puede cerrar el juego", "pode fechar o jogo", "игра может закрыться"));
            group("##iGhostEnabler", p.x + half + gapI, "DLSS Enabler", enabler, [&]() { RenderDispatchFlags(ctx); },
                  Lx("trails of the generated frames", "las estelas de lo generado", "os rastros dos quadros gerados", "шлейфы созданных кадров"),
                  Lx("the DLSS Enabler generator", "el generador DLSS Enabler", "o gerador DLSS Enabler", "генератор DLSS Enabler"),
                  Lx("no effect on other generators", "no actúa en otros generadores", "não age em outros geradores", "на другие не влияет"));
            return true;
        }
        if (is("Overlay"))
        {
            const int open = Bars(p, q, "overlay", { Lx("Sensors: sources and diagnosis", "Sensores: fuentes y diagnóstico", "Sensores: fontes e diagnóstico", "Датчики: источники и диагностика") });
            if (open >= 0)
            {
                // Where each reading comes from
                HwTelemetry::KeepAlive();
                const auto now = HwTelemetry::Get();
                const auto from = [&](const char* name, HwTelemetry::Metric metric) -> FactLine
                {
                    const auto& value = now.values[metric];
                    return { Tr(name), value.valid ? StrFmt("%s (%s)", HwTelemetry::SourceName(value.source), value.label) : std::string(HwNotAvailable()), value.valid ? pal::Text : pal::Text2, value.valid ? Led::Green : Led::Off };
                };
                const auto there = [&](const char* name, bool on) -> FactLine { return { name, Tr(on ? "detected" : "not detected"), on ? pal::Text : pal::Text2, on ? Led::Green : Led::Off }; };
                const float middle = p.y + 118.f;
                FactBox(p, ImVec2(q.x, middle), Lx("Programs that give the readings", "Programas que dan las lecturas", "Programas que dão as leituras", "Программы с показаниями"),
                        { there("HWiNFO", now.hwinfoAvailable), there("MSI Afterburner", now.afterburnerAvailable) }, 2);
                const float half = (q.x - p.x - gapI) * 0.5f;
                FactBox(ImVec2(p.x, middle + gapI), ImVec2(p.x + half, above.y), "GPU",
                        { from("GPU usage", HwTelemetry::GpuUsage), from("GPU temperature", HwTelemetry::GpuTemp), from("GPU hotspot", HwTelemetry::GpuHotspot), from("GPU power", HwTelemetry::GpuPower),
                          from("VRAM used", HwTelemetry::VramUsed), from("VRAM total", HwTelemetry::VramTotal) });
                FactBox(ImVec2(p.x + half + gapI, middle + gapI), above, Lx("CPU and memory", "CPU y memoria", "CPU e memória", "CPU и память"),
                        { from("CPU usage", HwTelemetry::CpuUsage), from("CPU temperature", HwTelemetry::CpuTemp), from("CPU power", HwTelemetry::CpuPower), from("RAM used", HwTelemetry::RamUsed) });
            }
            else if (narrow)
                TilePage("##iOverlay", p, above, OverlayTiles, 0, false, { Lx("Look", "Aspecto", "Aparência", "Вид"), Lx("What it shows", "Qué muestra", "O que mostra", "Что видно") });
            else
                TilePage("##iOverlay", p, above, OverlayTiles, 0, false,
                         { Lx("Look", "Aspecto", "Aparência", "Вид"), Lx("What it shows", "Qué muestra", "O que mostra", "Что видно"), "Hardware" });
            return true;
        }
        if (is("Appearance and menu"))
        {
            if (narrow)
            {
                const float keys = p.y + 296.f, changes = q.y - 164.f;
                StylePanel(p, ImVec2(q.x, keys - gapI));
                TilePage("##iMenu", ImVec2(p.x, keys), ImVec2(q.x, changes - gapI), MenuTiles, 0, false, { Lx("Menu", "Menú", "Menu", "Меню"), Lx("Keys", "Teclas", "Teclas", "Клавиши") });
                ChangesPanel(ImVec2(p.x, changes), q);
                return true;
            }
            const float split = p.y + (q.y - p.y) * 0.46f;
            StylePanel(p, ImVec2(q.x, split - gapI));
            TilePage("##iMenu", ImVec2(p.x, split), ImVec2(column(1) + width, q.y), MenuTiles, 0, false, { Lx("Menu", "Menú", "Menu", "Меню"), Lx("Keys", "Teclas", "Teclas", "Клавиши") });
            ChangesPanel(ImVec2(column(2), split), q);
            return true;
        }
        if (is("Profiles"))
        {
            // The game and the PC apart from the rest, and under them the three parts of the page
            const auto& gpu = HeaderGpu();
            const auto info = IdentifyGpu::getPrimaryGpu();
            const float body = p.y + (narrow ? 124.f : 82.f) + gapI;
            FactBox(p, ImVec2(q.x, body - gapI), Lx("Game and PC", "Juego y equipo", "Jogo e PC", "Игра и компьютер"),
                    { { Lx("Game", "Juego", "Jogo", "Игра"), !state.gameName.empty() ? state.gameName : state.gameExe, IlionTheme::InfoGold, Led::Off },
                      { "GPU", gpu.name, IlionProfiles::VendorColour(info.vendorId), Led::Off },
                      { Lx("Architecture", "Arquitectura", "Arquitetura", "Архитектура"), IlionProfiles::ArchOf(info).name, pal::Text, Led::Off },
                      { "API", ApiName(state.api != NotSelected ? state.api : state.swapchainApi), pal::Text, Led::Off },
                      { "FSR 4", std::string(magic_enum::enum_name(info.fsr4Support)), pal::Text, info.fsr4Support != FSR4Support::None ? Led::Green : Led::Off } },
                    narrow ? 2 : 5);
            // In Compact the library opens over the page
            const char* mine = Lx("My profiles", "Mis perfiles", "Meus perfis", "Мои профили");
            const char* recover = Lx("Import and restore", "Importar y recuperar", "Importar e recuperar", "Импорт и восстановление");
            const int open = narrow ? Bars(p, q, "profiles", { mine }) : -1;
            const float bottom = narrow ? above.y : q.y, share = bottom - 130.f - gapI;
            if (open == 0)
            {
                FlowBox("##iProfMine", ImVec2(p.x, body), above, mine,
                        [&]()
                        {
                            profilePart = 3;
                            IlionCommunityUi::ProfilesPanel(ctx);
                            profilePart = 0;
                        });
                return true;
            }
            const auto part = [&](int n, const char* id, int col, const char* title)
            {
                FlowBox(id, ImVec2(column(col), n == 4 ? share + gapI : body), ImVec2(column(col) + width, n == 1 ? share : bottom), title,
                        [&]()
                        {
                            profilePart = n;
                            IlionCommunityUi::ProfilesPanel(ctx);
                            profilePart = 0;
                        });
            };
            part(1, "##iProfOptimizer", 0, Lx("Smart optimizer", "Optimizador inteligente", "Otimizador inteligente", "Умный оптимизатор"));
            part(4, "##iProfRecover", 0, recover);
            // What runs now, read as the other pages: a name and its value, what it means on hover, and its keys below
            {
                const auto now = IlionProfiles::ReadActive(ctx, Lx);
                using Mark = IlionProfiles::Mark;
                const auto line = [&](const char* name, const IlionProfiles::ActiveFact& f, const ImVec4& colour = pal::Text) -> FactLine
                {
                    const bool alert = f.mark == Mark::Bad || f.mark == Mark::Restart;
                    return { name, f.value, alert ? pal::Red : f.mark == Mark::Wait ? pal::Yellow : colour,
                             f.mark == Mark::Ok ? Led::Green : f.mark == Mark::Wait ? Led::Yellow : alert ? Led::Red : Led::Off, f.tip };
                };
                const float x0 = column(1), x1 = column(1) + width, keysTop = bottom - 86.f, room = keysTop - gapI * 2.f - body, cut = body + 40.f + (room - 80.f) * 0.6f;
                FactBox(ImVec2(x0, body), ImVec2(x1, cut), Lx("Active upscaling", "Escalado activo", "Upscaling ativo", "Активное масштабирование"),
                        { line(Lx("Upscaler", "Escalador", "Upscaler", "Апскейлер"), now.scaler), line(Lx("Provider", "Proveedor", "Provedor", "Поставщик"), now.provider),
                          line(Lx("Model", "Modelo", "Modelo", "Модель"), now.model), line(Lx("Quality", "Calidad", "Qualidade", "Качество"), now.preset, pal::Green),
                          line(Lx("Resolution", "Resolución", "Resolução", "Разрешение"), now.resolution, IlionTheme::InfoCyan),
                          line(Lx("Who decides it", "Quién la decide", "Quem decide", "Кто решает"), now.control) });
                FactBox(ImVec2(x0, cut + gapI), ImVec2(x1, keysTop - gapI), Lx("Active Frame Generation", "Frame Generation activo", "Frame Generation ativo", "Активный Frame Generation"),
                        { line(Lx("State", "Estado", "Estado", "Состояние"), now.fg, now.fg.mark == Mark::Ok ? pal::Green : pal::Text2),
                          line(Lx("Generator", "Generador", "Gerador", "Генератор"), now.generator), line(Lx("Multiplier", "Multiplicador", "Multiplicador", "Множитель"), now.multiplier),
                          line(Lx("Comes from", "Viene de", "Vem de", "Источник"), now.route) });
                FlowBox("##iProfKeys", ImVec2(x0 - 15.f, keysTop), ImVec2(x1 + 8.f, bottom + 6.f), nullptr,
                        [&]()
                        {
                            profilePart = 2;
                            IlionCommunityUi::ProfilesPanel(ctx);
                            profilePart = 0;
                        });
            }
            if (!narrow)
                part(3, "##iProfMine", 2, mine);
            return true;
        }

        if (is("Pinned cards"))
        {
            size_t count = 0;
            const MenuBox* boxes = GetMenuBoxes(count);
            const std::string pinned = config->CustomTabCards.value_or_default();
            struct Known
            {
                int rows = 0;       // controls it has now; 0: nothing to show
                float foot = 0.0f;  // of what it warns of
                float tall = 0.0f;  // of the ones that keep their own drawing
                double at = -10.0;
            };
            static std::map<std::string, Known> known;
            const auto flows = [](const char* id) { return strcmp(id, "reshade") == 0 || strcmp(id, "benchmark") == 0 || strcmp(id, "upscaler") == 0 || strcmp(id, "ilion_ratio_control") == 0 || strcmp(id, "shader_times") == 0; };
            const auto facts = [](const char* id) { return strncmp(id, "status_", 7) == 0; };
            const auto drawBox = [&](const MenuBox& box)
            {
                if (box.draw != nullptr)
                    box.draw(ctx);
                else
                {
                    ScopedCard::SetFilter(box.id);
                    box.source(ctx);
                    ScopedCard::SetFilter(nullptr);
                }
            };

            // Left: which ones, by module, each with its switch
            int chosen = 0;
            for (size_t i = 0; i < count; i++)
                chosen += boxes[i].pinnable && IsBoxPinned(pinned, boxes[i].id);
            const float listW = narrow ? 250.f : width;
            const ImVec2 listEnd(p.x + listW, q.y - 50.f);
            IlionTheme::Tiles::Frame(dl, P(p), P(ImVec2(p.x + listW, q.y)), Lx("Choose your cards", "Elige tus tarjetas", "Escolha os seus cartões", "Выберите карточки"));
            {
                const std::string total = StrFmt("%d", chosen);
                Text(fUi, 17.f, ImVec2(listEnd.x - 15.f - Measure(fUi, 17.f, total.c_str()).x, p.y + 10.f), pal::Green, total.c_str());
            }
            PushContentStyle();
            ImGui::PushFont(fUi, U(17.f));
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
            if (BeginArea("##iPinList", ImVec2(p.x + 6.f, p.y + 40.f), ImVec2(listEnd.x - 4.f, listEnd.y)))
            {
                std::string now;
                bool changed = false;
                const char* last = nullptr;
                const float left = ImGui::GetCursorScreenPos().x, wide = ImGui::GetContentRegionAvail().x - U(6.f), rowH = std::floor(U(31.f));
                float y = ImGui::GetCursorScreenPos().y;
                ImDrawList* list = ImGui::GetWindowDrawList();
                for (size_t i = 0; i < count; i++)
                {
                    const MenuBox& box = boxes[i];
                    if (!box.pinnable)
                        continue;
                    if (last == nullptr || strcmp(last, box.tab) != 0)
                    {
                        last = box.tab;
                        list->AddText(fUi, U(15.f), ImVec2(left + U(9.f), y + U(11.f)), Col(pal::Green), Tr(box.tab));
                        const float after = fUi->CalcTextSizeA(U(15.f), FLT_MAX, 0.0f, Tr(box.tab)).x + U(20.f);
                        list->AddLine(ImVec2(left + after, y + U(19.f)), ImVec2(left + wide, y + U(19.f)), Col(pal::Line), 1.f);
                        y += U(32.f);
                    }
                    bool on = IsBoxPinned(pinned, box.id);
                    ImGui::PushID(box.id);
                    ImGui::SetCursorScreenPos(ImVec2(left, y));
                    ImGui::SetNextItemAllowOverlap();
                    if (ImGui::InvisibleButton("##row", ImVec2(wide, rowH)))
                        on = !on, changed = true;
                    if (ImGui::IsItemHovered())
                        list->AddRectFilled(ImVec2(left, y), ImVec2(left + wide, y + rowH), Col(pal::PanelHi), U(4.f));
                    const float size = IlionTheme::Tiles::FitSize(fUi, U(17.f), U(12.f), wide - U(76.f), Tr(box.name));
                    list->AddText(fUi, size, ImVec2(left + U(9.f), y + (rowH - size) * 0.5f), Col(on ? pal::Text : pal::Text2), Tr(box.name));
                    ImGui::SetCursorScreenPos(ImVec2(left + wide - U(narrow ? 54.f : 46.f), y + (rowH - ImGui::GetFrameHeight()) * 0.5f));
                    changed |= IlionTheme::Checkbox("##on", &on);
                    ImGui::PopID();
                    if (on)
                        now += (now.empty() ? "" : ",") + std::string(box.id);
                    y += rowH + U(1.f);
                }
                ImGui::SetCursorScreenPos(ImVec2(left, y));
                ImGui::Dummy(ImVec2(1.0f, U(4.f)));
                if (changed)
                    config->CustomTabCards = now;
            }
            ImGui::EndChild();
            ImGui::PopStyleVar();
            ImGui::PopFont();
            PopContentStyle();
            At(p.x + 10.f, q.y - 42.f);
            if (Button("##iPinReset", narrow ? Lx("Restore", "Restablecer", "Restaurar", "Сбросить") : Tr("Restore default layout"), ImVec2(listW - 20.f, 32.f), false, pal::Green, 16.f))
                config->CustomTabCards.reset();

            // Right: the cards, two by two in equal frames (one by one in Compact); what a game doesn't use now is left out
            const ImVec2 a(p.x + listW + gapI, p.y);
            PushContentStyle();
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
            int waiting = 0;
            if (BeginArea("##iPins", a, q))
            {
                ImDrawList* const outer = dl;
                dl = ImGui::GetWindowDrawList();
                const double time = ImGui::GetTime();
                struct Card
                {
                    const MenuBox* box;
                    float tall;
                    bool wide;
                };
                std::vector<Card> cards;
                for (size_t i = 0; i < count; i++)
                {
                    const MenuBox& box = boxes[i];
                    if (!box.pinnable || !IsBoxPinned(pinned, box.id))
                        continue;
                    Known& k = known[box.id];
                    if (strcmp(box.id, "ilion_regulator") == 0)
                        k.rows = 6;
                    else if (facts(box.id))
                    {
                        if (time - k.at > 1.0)
                            k.at = time, k.rows = (int) DataOf([&]() { HiddenDraw([&]() { drawBox(box); }); }).size();
                    }
                    else if (!flows(box.id) && k.rows == 0 && time - k.at > 1.0)
                    {
                        k.at = time;
                        TilePage((std::string("##probe_") + box.id).c_str(), a, q,
                                 [&]()
                                 {
                                     IlionTheme::Tiles::page.probe = IlionTheme::Tiles::page.open = true;
                                     drawBox(box);
                                     IlionTheme::Tiles::page.probe = IlionTheme::Tiles::page.open = false;
                                     k.rows = IlionTheme::Tiles::page.index;
                                 });
                    }
                    else if (flows(box.id) && k.tall <= 0.0f && time - k.at > 1.0)
                    {
                        k.at = time;
                        const float before = ImGui::GetCursorPosY();
                        HiddenDraw([&]() { ImGui::BeginGroup(); drawBox(box); ImGui::EndGroup(); });
                        (void) before;
                        k.tall = ImGui::GetItemRectSize().y / U(1.f) > 20.f ? 300.f : 0.0f;
                    }
                    if (flows(box.id) ? k.tall <= 0.0f : k.rows == 0)
                    {
                        waiting++;
                        continue;
                    }
                    const bool wide = narrow || flows(box.id) || k.rows > 10;
                    cards.push_back({ &box, flows(box.id) ? k.tall : strcmp(box.id, "ilion_regulator") == 0 ? 308.f : 44.f + (facts(box.id) ? 26.f : 54.f) * (wide && !narrow ? (k.rows + 1) / 2 : k.rows) + k.foot, wide });
                }
                // Lines of one wide card or two narrow ones; a narrow one alone takes the whole line
                struct Line
                {
                    std::vector<Card> cards;
                    float tall;
                };
                std::vector<Line> lines;
                std::vector<Card> thin, wides;
                for (const auto& card : cards)
                    (card.wide ? wides : thin).push_back(card);
                std::stable_sort(thin.begin(), thin.end(), [](const Card& x, const Card& y) { return x.tall < y.tall; });
                for (size_t i = 0; i < thin.size(); i += 2)
                    if (i + 1 < thin.size())
                        lines.push_back({ { thin[i], thin[i + 1] }, (std::max)(thin[i].tall, thin[i + 1].tall) });
                    else
                        lines.push_back({ { thin[i] }, thin[i].tall });
                for (const auto& card : wides)
                    lines.push_back({ { card }, card.tall });
                float total = 0.0f;
                for (auto& line : lines)
                    line.tall = (std::max)(line.tall, 96.f), total += line.tall + gapI;
                total -= gapI;
                const float room = q.y - p.y, stretch = total < room && !lines.empty() ? (room - total) / lines.size() : 0.0f;
                const float right = q.x - (total > room + 1.f ? 12.f : 0.f), half = (right - a.x - gapI) * 0.5f;
                float y = p.y - ImGui::GetScrollY() / U(1.f);
                for (const auto& line : lines)
                {
                    const float tall = line.tall + stretch;
                    for (size_t n = 0; n < line.cards.size(); n++)
                    {
                        const MenuBox& box = *line.cards[n].box;
                        const ImVec2 u(line.cards.size() > 1 ? a.x + n * (half + gapI) : a.x, y), v(line.cards.size() > 1 ? u.x + half : right, y + tall);
                        if (v.y < p.y || u.y > q.y)
                            continue;
                        Known& k = known[box.id];
                        const std::string title = std::string(Tr(box.name)) + "  ·  " + Tr(box.tab), id = std::string("##iPin_") + box.id;
                        if (strcmp(box.id, "ilion_regulator") == 0)
                            RegulatorPanel(u, v);
                        else if (facts(box.id))
                            FactBox(u, v, title.c_str(), FactsOf([&]() { HiddenDraw([&]() { drawBox(box); }); }), !narrow && (line.cards[n].wide || line.cards.size() == 1) ? 2 : 1);
                        else if (flows(box.id))
                            FlowBox(id.c_str(), u, v, title.c_str(),
                                    [&]()
                                    {
                                        const float from = ImGui::GetCursorPosY();
                                        drawBox(box);
                                        const float natural = (ImGui::GetCursorPosY() - from) / U(1.f) + 58.f;
                                        k.tall = natural < 70.f ? 0.0f : (std::min)(natural, 440.f);
                                    });
                        else
                            SheetPage(id.c_str(), u, v, title.c_str(), Lx("Not used by this game now", "Este juego no lo usa ahora", "Este jogo não o usa agora", "Сейчас не используется"),
                                      [&]()
                                      {
                                          NameReprojection();
                                          drawBox(box);
                                          k.rows = IlionTheme::Tiles::page.index;
                                          k.foot = (std::min)((int) IlionTheme::Tiles::page.notes.size(), 3) * 34.f;
                                      },
                                      line.cards.size() == 1 && !narrow ? k.rows > 1 ? 2 : 1 : 1);
                    }
                    y += tall + gapI;
                }
                ImGui::SetCursorPosY(0.0f);
                if (total > room + 1.f)
                    ImGui::Dummy(ImVec2(1.0f, U(total)));
                dl = outer;
                if (lines.empty())
                {
                    IlionTheme::Tiles::Frame(ImGui::GetWindowDrawList(), P(a), P(q), Lx("Your cards", "Tus tarjetas", "Os seus cartões", "Ваши карточки"));
                    const char* text = chosen == 0 ? Lx("Turn on at the left the ones you want here", "Enciende a la izquierda las que quieras tener aquí", "Ligue à esquerda os que quiser ter aqui", "Включите слева нужные карточки")
                                                   : Lx("This game uses none of the chosen ones now", "Este juego no usa ahora ninguna de las elegidas", "Este jogo não usa agora nenhum dos escolhidos", "Сейчас игра не использует выбранные карточки");
                    Text(fUi, 18.f, ImVec2((a.x + q.x - Measure(fUi, 18.f, text).x) * 0.5f, (p.y + q.y) * 0.5f), pal::Text2, text);
                }
            }
            ImGui::EndChild();
            ImGui::PopStyleVar();
            PopContentStyle();
            return true;
        }

        if (is("Status"))
        {
            const char* filesName = Lx("Files, hooks and start of the upscaler", "Archivos, ganchos e inicio del escalador", "Arquivos, ganchos e início do upscaler", "Файлы, перехваты и запуск");
            const char* diagName = Lx("Diagnosis of the upscaler", "Diagnóstico del escalador", "Diagnóstico do upscaler", "Диагностика апскейлера");
            const char* moreName = Lx("Networks and technologies", "Redes y tecnologías", "Redes e tecnologias", "Сети и технологии");
            const int bar = narrow ? Bars(p, q, "statusC", { moreName, Lx("Files and hooks", "Archivos y ganchos", "Arquivos e ganchos", "Файлы и перехваты"), Lx("Diagnosis", "Diagnóstico", "Diagnóstico", "Диагностика") })
                                   : Bars(p, q, "status", { filesName, diagName });
            const int open = narrow ? bar - 1 : bar;
            // The boxes of a page: three by line, or one under the other in Compact, as tall as their lines ask
            struct Titled
            {
                const char* title;
                std::vector<FactLine> lines;
            };
            std::vector<Titled> boxes_;
            const auto place = [&]()
            {
                if (!narrow)
                {
                    const int rows = ((int) boxes_.size() + 2) / 3;
                    const float tall = (above.y - p.y - gapI * (rows - 1)) / rows;
                    for (int i = 0; i < (int) boxes_.size(); i++)
                    {
                        const float y = p.y + (i / 3) * (tall + gapI);
                        FactBox(ImVec2(column(i % 3), y), ImVec2(column(i % 3) + width, y + tall), boxes_[i].title, boxes_[i].lines);
                    }
                    return;
                }
                int all = 0;
                for (const auto& box : boxes_)
                    all += (std::max)(1, ((int) box.lines.size() + 1) / 2);
                const float each = (above.y - p.y - gapI * (boxes_.size() - 1) - 43.f * boxes_.size()) / (std::max)(all, 1);
                float y = p.y;
                for (const auto& box : boxes_)
                {
                    const float tall = 43.f + each * (std::max)(1, ((int) box.lines.size() + 1) / 2);
                    FactBox(ImVec2(p.x, y), ImVec2(q.x, y + tall), box.title, box.lines, 2);
                    y += tall + gapI;
                }
            };
            const auto card = [&](const char* id) -> const std::vector<StateFact>&
            {
                return DataOf([&]() { HiddenDraw([&]() { ScopedCard::SetFilter(id); RenderStatusInfo(ctx); ScopedCard::SetFilter(nullptr); }); });
            };
            if (open == 0)
            {
                auto files = LinesOf(card("status_detected"));
                const auto fg = state.CurrentFG();
                files.push_back({ Lx("FG and Reflex frames", "Fotogramas FG y Reflex", "Quadros FG e Reflex", "Кадры FG и Reflex"), StrFmt("%llu / %llu", fg != nullptr ? (unsigned long long) fg->FrameCount() : 0ull, (unsigned long long) state.reflexFrameId), pal::Text, Led::Off });
                boxes_.push_back({ Tr("Detected"), files });
                boxes_.push_back({ Tr("Hooks / Config"), LinesOf(card("status_hooks")) });
                auto start = LinesOf(card("status_init"));
                if (start.empty())
                    start.push_back({ Tr("State"), Lx("Needs an active upscaler", "Con un escalador activo", "Com um upscaler ativo", "Нужен активный апскейлер"), pal::Text2, Led::Off });
                boxes_.push_back({ Tr("Init Flags"), start });
                if (narrow)
                {
                    const auto v = state.streamlineVersion;
                    const bool found = v.major != 0 || v.minor != 0 || v.patch != 0, reflex = ReflexHooks::isReflexHooked(), input = state.activeFgInput == FGInput::DLSSG;
                    boxes_.push_back({ "Streamline", { { Lx("Version", "Versión", "Versão", "Версия"), found ? StrFmt("%u.%u.%u", v.major, v.minor, v.patch) : std::string(Tr("not detected")), pal::Text, found ? Led::Green : Led::Off },
                                                       { Lx("Reflex hooked", "Reflex enganchado", "Reflex conectado", "Reflex перехвачен"), Tr(reflex ? "yes" : "no"), pal::Text, reflex ? Led::Green : Led::Off },
                                                       { Lx("DLSSG as input", "DLSSG como entrada", "DLSSG como entrada", "DLSSG как вход"), Tr(input ? "yes" : "no"), pal::Text, input ? Led::Green : Led::Off },
                                                       { Lx("DLSSG frames", "Fotogramas DLSSG", "Quadros DLSSG", "Кадры DLSSG"), state.DlssgDetectedInterpolationCount() > 0 ? DlssgMultiplierText(state.DlssgDetectedInterpolationCount()) : std::string("-"), pal::Text, Led::Off } } });
                }
                place();
                return true;
            }
            if (open == 1)
            {
                const auto diag = FfxApiProxy::SrDiagGetSnapshot();
                static std::wstring hashed;
                static std::string hash;
                static double looked = 0.0;
                const auto path = FfxApiProxy::Dx12Module_SR_Path();
                if (hashed != path)
                    hashed = path, hash.clear(), FSR4Versions::RequestHash(path);
                if (hash.empty() && ctx.now - looked > 500.0)
                    looked = ctx.now, hash = FSR4Versions::HashForPath(path);
                const auto dash = [](const std::string& text) { return text.empty() ? std::string("-") : text; };
                const float split = p.y + (above.y - p.y) * 0.60f;
                const std::string file = wstring_to_string(diag.activePath.empty() ? path : diag.activePath);
                FactBox(p, ImVec2(q.x, split - gapI), Lx("What runs the upscaling", "Quién ejecuta el escalado", "Quem executa o upscaling", "Кто выполняет масштабирование"),
                        { { Lx("Chosen", "Elegido", "Escolhido", "Выбрано"), dash(Tr(diag.selectedName.c_str())), pal::Text, Led::Off },
                          { Lx("Working", "Funcionando", "Funcionando", "Работает"), dash(Tr(diag.activeName.c_str())), pal::Text, diag.statusLevel == 0 ? Led::Green : diag.statusLevel == 2 ? Led::Red : Led::Yellow },
                          { Tr("State"), dash(Tr(diag.status.c_str())), pal::Text, Led::Off },
                          { Lx("Calls and errors", "Llamadas y errores", "Chamadas e erros", "Вызовы и ошибки"), StrFmt("%llu / %llu", diag.activeDispatchCount, diag.activeErrorCount), diag.activeErrorCount > 0 ? pal::Orange : pal::Text, Led::Off },
                          { Lx("Last change", "Último cambio", "Última mudança", "Последняя смена"), dash(diag.observedSwitch), pal::Text, Led::Off },
                          { Lx("Asked", "Pedido", "Pedido", "Запрос"), dash(diag.switchResult), pal::Text, Led::Off },
                          { Lx("Context", "Contexto", "Contexto", "Контекст"), dash(diag.createResult), pal::Text, Led::Off },
                          { Lx("Traced by", "Rastreado por", "Rastreado por", "Определено по"), dash(Tr(diag.resolvedBy.c_str())), pal::Text, Led::Off },
                          { Lx("Driver's provider", "Proveedor del driver", "Provedor do driver", "Провайдер драйвера"), diag.driverProvider.empty() ? std::string(Tr("not requested")) : diag.driverProvider, pal::Text, Led::Off },
                          { Lx("File", "Archivo", "Arquivo", "Файл"), dash(file), pal::Text2, Led::Off },
                          { "SHA-256", hash.empty() ? std::string(path.empty() ? "-" : Tr("calculating...")) : hash, pal::Text2, Led::Off } },
                        2);
                const float middle = p.x + (q.x - p.x - gapI) * 0.5f, half = split + (above.y - split + gapI) * 0.5f; // one under the other in Compact
                FlowBox("##iVerify", ImVec2(p.x, split), narrow ? ImVec2(q.x, half - gapI) : ImVec2(middle, above.y), Lx("Visual verification", "Verificación visual", "Verificação visual", "Визуальная проверка"),
                        [&]()
                        {
                            dllDiagPart = 2;
                            RenderUpscalerDllDiagnostics(ctx);
                            dllDiagPart = 0;
                        });
                FlowBox("##iCompareUp", narrow ? ImVec2(p.x, half) : ImVec2(middle + gapI, split), above, Lx("Comparison and shader times", "Comparación y tiempos de shaders", "Comparação e tempos de shaders", "Сравнение и время шейдеров"),
                        [&]()
                        {
                            dllDiagPart = 3;
                            RenderUpscalerDllDiagnostics(ctx);
                            dllDiagPart = 0;
                            if (!state.detailedGpuTimes.empty())
                                RenderShaderTimes(ctx);
                        });
                return true;
            }

            const auto& gpu = HeaderGpu();
            const auto& mode = state.currentSwapchainDesc.BufferDesc;
            const auto& system = card("status_system");
            {
                auto lines = LinesOf(system, { "Game", "Quirks", "API", "Swapchain" });
                lines.insert(lines.begin(), { { "GPU", gpu.name, pal::Text, Led::Off }, { "Driver", gpu.driver, pal::Text, Led::Off } });
                lines.push_back({ Lx("Screen", "Pantalla", "Tela", "Экран"), mode.Width == 0 ? std::string("-") : screenHz > 0 ? StrFmt("%ux%u, %d Hz", mode.Width, mode.Height, screenHz) : StrFmt("%ux%u", mode.Width, mode.Height), IlionTheme::InfoCyan, Led::Off });
                lines.push_back({ "ILION", [] { std::string base = BuildInfo::ProductName(); return std::string("v") + BuildInfo::IlionVersion() + "  ·  " + base.substr(0, base.find(" (")); }(), pal::Text, Led::Off });
                boxes_.push_back(Titled { Lx("Game and PC", "Juego y equipo", "Jogo e PC", "Игра и компьютер"), lines });
            }
            boxes_.push_back(Titled { kSections[1].name[li], LinesOf(system, { "Input", "Upscaler", "Render", "Output", "Display", "Frames", "Ratio override", "Mipmap bias", "Anisotropy" }) });
            boxes_.push_back(Titled { kSections[2].name[li], FgLines(true) });
            {
                LatencyReport report;
                latencyReportOut = &report;
                latencyReportOnly = true;
                RenderIntelligentLatency(ctx);
                latencyReportOnly = false;
                latencyReportOut = nullptr;
                IlionLatency::MenuWants();
                const auto latency = IlionLatency::Get(LatencyReducerId());
                const bool valid = state.swapchainApi == DX12 && latency.valid && latency.system >= 0.0;
                const auto regulator = IlionRegulator::CurrentState();
                const float limit = config->FramerateLimit.value_or_default();
                boxes_.push_back(Titled { kSections[3].name[li],
                        { { Tr("Technology"), report.name, pal::Text, report.running ? Led::Green : report.enabled ? Led::Yellow : Led::Off },
                          { Tr("State"), report.status, report.colour, Led::Off },
                          { Tr("Game"), report.request, pal::Text, Led::Off },
                          { Lx("ILION latency (estimated)", "Latencia ILION (estimada)", "Latência ILION (estimada)", "Задержка ILION (оценка)"), valid ? StrFmt("%.1f ms", latency.system) : std::string("-"), valid ? IlionTheme::LatencyLevel(latency.system) : pal::Text2, Led::Off },
                          { Lx("Latency regulator", "Regulador", "Regulador", "Регулятор"), regulator == IlionRegulator::Status::Off ? IlionTheme::Tiles::offOn[0] : regulator == IlionRegulator::Status::Active ? IlionTheme::Tiles::offOn[1] : Lx("Waiting", "En pausa", "Em pausa", "Пауза"), pal::Text,
                            regulator == IlionRegulator::Status::Active ? Led::Green : regulator == IlionRegulator::Status::Off ? Led::Off : Led::Yellow },
                          { Lx("FPS limit", "Límite de FPS", "Limite de FPS", "Лимит FPS"), limit > 0.5f ? StrFmt("%.0f", limit) : std::string(Lx("None", "Sin límite", "Sem limite", "Нет")), pal::Text, limit > 0.5f ? Led::Green : Led::Off } } });
            }
            {
                auto lines = FactsOf([&]() { HiddenDraw([&]() { RenderNeuralRendering(ctx); }); });
                if (lines.size() > 2)
                    lines.erase(lines.begin(), lines.begin() + 2); // the frame rates have their own box
                lines.insert(lines.begin(), { "Neural Rendering", !DlssNr::Mochi::FilesPresentSeen() ? Lx("not installed", "no instalado", "não instalado", "не установлен") : DlssNr::Mochi::RecentlyActive() ? Lx("processing", "procesando", "processando", "обрабатывает") : config->DlssNrEnabled.value_or_default() ? Lx("waiting", "en espera", "em espera", "ожидание") : IlionTheme::Tiles::offOn[0], DlssNr::Mochi::RecentlyActive() ? pal::Text : pal::Text2, DlssNr::Mochi::RecentlyActive() ? Led::Green : config->DlssNrEnabled.value_or_default() ? Led::Yellow : Led::Off });
                const auto ray = IlionOpenRr::Get();
                const bool runs = ray.install.loaded && IlionOpenRr::RrRunning(ray.telemetry);
                lines.push_back({ "Ray Reconstruction", !ray.install.loaded ? Lx("not installed", "no instalado", "não instalado", "не установлен") : runs ? StrFmt("%ux%u -> %ux%u", ray.telemetry.renderW, ray.telemetry.renderH, ray.telemetry.outputW, ray.telemetry.outputH) : std::string(Lx("idle", "en reposo", "em repouso", "ожидание")),
                                  runs ? pal::Text : pal::Text2, runs ? Led::Green : ray.install.loaded ? Led::Yellow : Led::Off });
                boxes_.push_back(Titled { Lx("Neural networks", "Redes neuronales", "Redes neurais", "Нейросети"), lines });
            }
            {
                const auto there = [&](const char* name, bool is_, const char* word = nullptr) -> FactLine
                { return { name, word != nullptr ? word : is_ ? Lx("Ready", "Disponible", "Disponível", "Готово") : Lx("Not here", "No está", "Ausente", "Нет"), is_ ? pal::Text : pal::Text2, is_ ? Led::Green : Led::Off }; };
                const auto fsr4 = ctx.primaryGpu->fsr4Support;
                boxes_.push_back(Titled { Lx("Available here", "Disponible aquí", "Disponível aqui", "Доступно здесь"),
                        { there("FSR 4", fsr4 != FSR4Support::None, fsr4 == FSR4Support::None ? Lx("Not on this GPU", "No en esta GPU", "Não nesta GPU", "Не на этой GPU") : IsFsr4Int8(fsr4) ? "INT8" : Lx("Full", "Completo", "Completo", "Полный")),
                          there("FSR (FFX)", FfxApiProxy::Dx12Module() != nullptr), there("XeSS", state.libxessExists || XeSSProxy::Module() != nullptr), there("DLSS", state.NVNGX_DLSS_Path.has_value()),
                          there("ReShade", IlionReShade::Get().moduleFound), there("OptiPatcher", state.isOptiPatcherSucceed) } });
            }
            if (narrow) // four on the page and two behind its bar
                boxes_ = bar == 0 ? std::vector<Titled>(boxes_.begin() + 4, boxes_.end()) : std::vector<Titled>(boxes_.begin(), boxes_.begin() + 4);
            place();
            return true;
        }

        if (is("Compatibility"))
        {
            const int open = Bars(p, q, "compat", { Lx("FSR camera, resource barriers and root signatures", "Cámara de FSR, barreras de recursos y firmas raíz", "Câmera do FSR, barreiras de recursos e assinaturas raiz", "Камера FSR, барьеры и корневые сигнатуры") });
            const char* upscaling = Lx("Needs an active upscaler", "Con un escalador activo", "Com um upscaler ativo", "Нужен активный апскейлер");
            if (open == 0)
            {
                const float middle = p.x + (q.x - p.x - gapI) * 0.5f;
                SheetPage("##iCompatFsr", p, ImVec2(middle, above.y), Tr("FSR Common Settings"), Lx("Only with FSR upscaling or FSR frame generation", "Solo con escalado FSR o generación FSR", "Só com upscaling FSR ou geração FSR", "Только с FSR"),
                          [&]() { RenderFsrCommonSettings(ctx); }, 1);
                SheetPage("##iCompatBarriers", ImVec2(middle + gapI, p.y), above, Lx("Resource barriers and root signatures", "Barreras de recursos y firmas raíz", "Barreiras de recursos e assinaturas raiz", "Барьеры и корневые сигнатуры"), upscaling,
                          [&]()
                          {
                              for (const char* id : { "barriers", "root_signatures" })
                              {
                                  ScopedCard::SetFilter(id);
                                  RenderAdvancedSettings(ctx);
                              }
                              ScopedCard::SetFilter(nullptr);
                          },
                          1);
                return true;
            }
            PanelPage("##iCompat", p, above,
                      [&]()
                      {
                          auto& page = IlionTheme::Tiles::page;
                          page.open = true;
                          page.panel = 0;
                          RenderUpscalerInputsSettings(ctx);
                          page.panel = 1;
                          const int before = page.index;
                          RenderInitFlagsSettings(ctx);
                          if (page.index == before)
                          {
                              IlionTheme::Tiles::Name(Tr("Init Flags"));
                              TileUnavailable(upscaling);
                          }
                          page.panel = 2;
                          for (const char* id : { "plugins", "shaders_limits", "spoofing" })
                          {
                              ScopedCard::SetFilter(id);
                              RenderAdvancedSettings(ctx);
                          }
                          ScopedCard::SetFilter(nullptr);
                          page.open = false;
                      },
                      { Tr("Upscaler Inputs"), Lx("Image the game gives", "Imagen que da el juego", "Imagem que o jogo dá", "Данные от игры"), Lx("Start, hooks and limits", "Inicio, ganchos y límites", "Início, ganchos e limites", "Запуск, перехваты и пределы") });
            return true;
        }

        if (is("Log"))
        {
            // The settings of the log and, beside them, its last lines
            static std::vector<std::string> tail;
            static double readAt = -10.0;
            static unsigned long long size = 0;
            const std::filesystem::path file(config->LogFileName.value_or_default());
            if (ImGui::GetTime() - readAt > 1.0)
            {
                readAt = ImGui::GetTime();
                tail.clear();
                size = 0;
                const HANDLE h = CreateFileW(file.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
                if (h != INVALID_HANDLE_VALUE)
                {
                    LARGE_INTEGER all {}, from {};
                    GetFileSizeEx(h, &all);
                    size = (unsigned long long) all.QuadPart;
                    from.QuadPart = (std::max)(0ll, all.QuadPart - 12000ll);
                    SetFilePointerEx(h, from, nullptr, FILE_BEGIN);
                    std::string text(12000, '\0');
                    DWORD got = 0;
                    ReadFile(h, text.data(), (DWORD) text.size(), &got, nullptr);
                    CloseHandle(h);
                    text.resize(got);
                    std::istringstream lines(text);
                    std::string line;
                    while (std::getline(lines, line))
                    {
                        while (!line.empty() && (line.back() == '\r' || line.back() == ' '))
                            line.pop_back();
                        if (!line.empty())
                            tail.push_back(line);
                    }
                    if (from.QuadPart > 0 && !tail.empty())
                        tail.erase(tail.begin()); // cut at its start
                }
            }
            const float logTop = narrow ? p.y + 250.f + gapI : p.y;
            SheetPage("##iLog", p, narrow ? ImVec2(q.x, logTop - gapI) : ImVec2(column(0) + width, q.y), Tr("Logging"), "-",
                      [&]()
                      {
                          RenderLoggingSettings(ctx);
                          IlionTheme::Tiles::Fact(Lx("File", "Archivo", "Arquivo", "Файл"), wstring_to_string(file.filename().wstring()).c_str(), pal::Text);
                          IlionTheme::Tiles::Explain(wstring_to_string(file.parent_path().wstring()).c_str());
                          IlionTheme::Tiles::Fact(Lx("Size", "Tamaño", "Tamanho", "Размер"), size > 0 ? size > 1048576 ? StrFmt("%.1f MB", size / 1048576.0).c_str() : StrFmt("%.0f KB", size / 1024.0).c_str() : "-", pal::Text);
                          IlionTheme::Tiles::Explain(Lx("It starts again each time the game does", "Empieza de nuevo cada vez que arranca el juego", "Recomeça cada vez que o jogo inicia", "Начинается заново при каждом запуске игры"));
                      },
                      narrow ? 2 : 1);
            const ImVec2 a(narrow ? p.x : column(1), logTop);
            IlionTheme::Tiles::Frame(dl, P(a), P(q), Lx("Last lines", "Últimas líneas", "Últimas linhas", "Последние строки"));
            const float each = 20.f, top = a.y + 44.f;
            const int fit = (int) ((q.y - 8.f - top) / each);
            if (tail.empty())
            {
                const char* text = Lx("Nothing written yet: turn on «To File»", "Aún no hay nada escrito: enciende «A archivo»", "Ainda não há nada escrito: ligue «Para arquivo»", "Пока ничего не записано: включите запись в файл");
                Text(fUi, 17.f, ImVec2((a.x + q.x - Measure(fUi, 17.f, text).x) * 0.5f, (p.y + q.y) * 0.5f), pal::Text2, text);
            }
            dl->PushClipRect(P(a.x + 8.f, top - 4.f), P(q.x - 8.f, q.y - 4.f), true);
            const int start = (std::max)(0, (int) tail.size() - fit);
            for (int i = start; i < (int) tail.size(); i++)
            {
                // "[hh:mm:ss.ffffff] [L] text": the time short, its level as a colour
                const std::string& line = tail[i];
                const size_t mark = line.find("] [");
                const char level = mark != std::string::npos && mark + 3 < line.size() ? line[mark + 3] : 'I';
                const bool whole = mark != std::string::npos && line[0] == '[' && line.size() > mark + 6;
                const float y = top + (i - start) * each;
                const ImVec4 tone = level == 'E' || level == 'C' ? pal::Red : level == 'W' ? pal::Yellow : pal::Text2;
                if (whole)
                    dl->AddText(fUi, U(14.f), P(a.x + 15.f, y), Col(pal::Dim), line.substr(1, 8).c_str());
                dl->AddText(fUi, U(14.f), P(a.x + (whole ? 88.f : 15.f), y), Col(tone), whole ? line.c_str() + mark + 6 : line.c_str());
            }
            dl->PopClipRect();
            return true;
        }
        return false;
    };
