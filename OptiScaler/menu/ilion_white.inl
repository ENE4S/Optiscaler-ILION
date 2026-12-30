// ILION, the white and orange style (design 3): its own shape. A line of names at the top, and under it the chain a frame
// goes through: the game, the upscaler, frame generation, latency and the screen. Each link says how it goes and opens its
// page; the page takes the whole width, and the machine is told at the foot. Included inside ilion_design.inl, with what
// it has at hand. Every figure is one ILION measures; what isn't measured shows "-".
{
    const std::string none = "-";
    const auto fgNow = IlionDynamicMfg::Get();
    const bool generating = fgNow.multiplier > 1 && !fgNow.backendError &&
                            (fgNow.gen == IlionDynamicMfg::Gen::Confirmed || fgNow.gen == IlionDynamicMfg::Gen::Detected);
    const double ft = std::isfinite(ctx.frameTime) && ctx.frameTime > 0.0 ? ctx.frameTime : 0.0;
    const double total = generating && fgNow.own ? (fgNow.finalMeasured ? (double) fgNow.finalFps : 0.0) : ft > 0.0 ? 1000.0 / ft : 0.0;
    const double base = generating ? (fgNow.baseMeasured ? (double) fgNow.baseFps : 0.0) : total;

    // A text at a point, smaller when it doesn't fit in its room
    const auto fitted = [&](float size, float minimum, ImVec2 p, float room, const ImVec4& colour, const std::string& text, bool right = false)
    {
        while (size > minimum && Measure(fBold, size, text.c_str()).x > room)
            size -= 0.5f;
        const float width = Measure(fBold, size, text.c_str()).x;
        dl->PushClipRect(P(right ? p.x - room : p.x, p.y - size), P(right ? p.x + 2 : p.x + room, p.y + size * 2.f), true);
        Text(fBold, size, ImVec2(right ? p.x - width : p.x, p.y), colour, text.c_str());
        dl->PopClipRect();
        return (std::min)(width, room);
    };

    // The line of names ---------------------------------------------------------------------------------------------
    Text(fBold, 36.f, ImVec2(24, 17), pal::Text, "ILION");
    {
        static const int order[] = { 0, 4, 5, kProfilesSection, kCommunitySection, kGpuTuningSection, 6, 7 };
        constexpr float first = 176.f, last = 1330.f, gap = 34.f;
        float size = 21.f;
        const auto whole = [&]()
        {
            float width = -gap;
            for (const int i : order)
                if (sectionShown(i))
                    width += Measure(fUi, size, navName[i][li]).x + gap;
            return width;
        };
        while (size > 15.f && whole() > last - first)
            size -= 0.5f;
        float x = first;
        for (const int i : order)
        {
            if (!sectionShown(i))
                continue;
            const float width = Measure(fUi, size, navName[i][li]).x;
            const bool hov = pick(i, ImVec2(x - gap * 0.5f, 10), ImVec2(x + width + gap * 0.5f, 60)), sel = section == i;
            Text(fUi, size, ImVec2(x, 25), sel || hov ? pal::Text : pal::Text2, navName[i][li]);
            if (sel)
                dl->AddRectFilled(P(x, 54), P(x + width, 57), Col(pal::Green));
            else if (hov)
                dl->AddRectFilled(P(x, 54), P(x + width, 55.5f), Col(pal::Dim));
            x += width + gap;
        }
        At(x1 - 210 - 16 - 130, 14);
        if (Button("##ShellClose", Tr("Close"), ImVec2(130, 46), false, pal::Green, 20.f))
            CloseMainMenu(io);
        At(x1 - 210, 14);
        if (Button("##ShellSave", Lx("Save settings", "Guardar ajustes", "Salvar ajustes", "Сохранить"), ImVec2(210, 46), false, pal::Orange, 20.f))
            SaveSettingsNow();
        DrawSaveFlash();
    }

    // The chain -----------------------------------------------------------------------------------------------------
    static std::vector<double> line;
    line.clear();
    for (const double t : state.frameTimes)
        if (t > 0.0)
            line.push_back(t);
    static double low1 = 0.0;
    static uint64_t lowTick = 0;
    if (GetTickCount64() - lowTick > 500)
    {
        lowTick = GetTickCount64();
        low1 = 0.0;
        if (line.size() >= 100)
        {
            std::vector<double> slow = line;
            const size_t worst = slow.size() / 100;
            std::partial_sort(slow.begin(), slow.begin() + worst, slow.end(), std::greater<double>());
            double sum = 0.0;
            for (size_t i = 0; i < worst; i++)
                sum += slow[i];
            low1 = 1000.0 / (sum / (double) worst);
        }
    }

    const auto rr = IlionOpenRr::Get();
    const bool rrOn = rr.install.loaded && IlionOpenRr::RrRunning(rr.telemetry);
    const char* offText = IlionTheme::Tiles::offOn[0];
    const char* restartText = Lx("Restart the game", "Reinicia el juego", "Reinicie o jogo", "Перезапуск");
    {
        const bool ownUpscaler = upscalerOn && feature->RenderWidth() > 0, rrUpscaler = !ownUpscaler && rrOn && rr.telemetry.renderW > 0;
        const bool upscaling = ownUpscaler || rrUpscaler;
        const unsigned inW = ownUpscaler ? feature->RenderWidth() : rr.telemetry.renderW, inH = ownUpscaler ? feature->RenderHeight() : rr.telemetry.renderH;
        const unsigned outW = ownUpscaler ? feature->TargetWidth() : rrUpscaler ? rr.telemetry.outputW : state.currentSwapchainDesc.BufferDesc.Width;
        const unsigned outH = ownUpscaler ? feature->TargetHeight() : rrUpscaler ? rr.telemetry.outputH : state.currentSwapchainDesc.BufferDesc.Height;
        std::string tech = rrUpscaler ? std::string("Ray Reconstruction") : upscaling ? UpscalerLabel(feature) : std::string(offText);
        if (const size_t cut = (std::min)(tech.find(" \xC2\xB7"), tech.find(" (")); cut != std::string::npos)
            tech.resize(cut);
        double upSum = 0.0;
        int upCount = 0;
        const auto& upTimes = state.upscaleTimes;
        for (size_t k = upTimes.size() > 60 ? upTimes.size() - 60 : 0; k < upTimes.size(); k++)
            if (upTimes[k] > 0.0)
                upSum += upTimes[k], upCount++;
        const bool timed = rrUpscaler ? rr.telemetry.haveStats : upscaling && upCount > 0 && state.UpscalerTimed();
        const double upMs = !timed ? 0.0 : rrUpscaler ? (double) rr.telemetry.rawLast : upSum / upCount;

        IlionLatency::MenuWants();
        const auto latency = IlionLatency::Get(LatencyReducerId());
        const bool latencyValid = state.swapchainApi == DX12 && latency.valid && latency.system >= 0.0;
        const bool reducing = InputCommon::low_latency_on() && InputCommon::active_output() != LowLatencyMode::None;
        const char* reducerName = IlionLatency::TechName(InputCommon::active_output());

        const bool upNow = ImGui::GetTime() - lastApplyAt < 6.0 && lastApply != Apply::Hot;
        const bool fgPending = FgNeedsRestart();
        const bool fgLoaded = fgNow.provider != IlionDynamicMfg::Provider::None && state.swapchainApi != API::DX11, fgBad = fgNow.backendError || fgNow.notPresented;

        std::string api = ApiName(state.api != NotSelected ? state.api : state.swapchainApi);
        if (IdentifyGpu::gameUsesDxvk())
            api += " (DXVK)";
        else if (IdentifyGpu::gameUsesVkd3dProton())
            api += " (VKD3D)";
        const std::string game = !state.gameName.empty() ? state.gameName : state.gameExe;

        struct Link
        {
            int section;
            const char* name;
            std::optional<Led> lamp;
            std::string value;
            ImVec4 colour;
            std::string first, second; // what it is, and its figure
            ImVec4 firstColour, secondColour;
        };
        const Link links[] = {
            { 0, Lx("Game", "Juego", "Jogo", "Игра"), std::nullopt, base > 0.0 ? StrFmt("%.0f FPS", base) : none, base > 0.0 ? IlionTheme::FpsBand(base) : pal::Text2,
              game.empty() ? none : game, HeaderGpu().name + "  ·  " + api, IlionTheme::InfoGold, pal::Text2 },
            { 1, navName[1][li], upNow ? (lastApply == Apply::Restart ? Led::Orange : Led::Yellow) : upscaling ? Led::Green : Led::Red,
              upNow ? std::string(lastApply == Apply::Restart ? restartText : Lx("Applying...", "Aplicando...", "Aplicando...", "Применяется...")) : tech, pal::Text,
              upscaling ? StrFmt("%ux%u  >  %ux%u", inW, inH, outW, outH) : outW > 0 ? StrFmt("%ux%u", outW, outH) : none,
              std::string(Lx("Takes ", "Tarda ", "Leva ", "Время ")) + (timed ? StrFmt("%.2f ms", upMs) : none), IlionTheme::InfoCyan, timed ? IlionTheme::UpscalerLevel(upMs) : pal::Text2 },
            { 2, "Frame Gen", fgBad ? Led::Red : generating ? Led::Green : fgPending ? Led::Orange : fgLoaded ? Led::Yellow : Led::Red,
              fgBad ? std::string("Error") : generating ? (fgNow.ratioX100 > 0 ? IlionDynamicMfg::TimesX(fgNow) : std::string(Lx("Measuring...", "Midiendo...", "Medindo...", "Измеряется..."))) : fgPending ? std::string(restartText)
              : fgLoaded ? std::string(Lx("Loaded, paused", "Cargado, sin generar", "Carregado, sem gerar", "Загружен, пауза")) : std::string(offText),
              generating && fgNow.ratioX100 > 0 ? IlionTheme::MultiplierTone(fgNow.multiplier) : pal::Text, fgLoaded ? std::string(fgNow.name) : none,
              generating && base > 0.0 && total >= base ? StrFmt(Lx("%.0f FPS generated", "%.0f FPS generados", "%.0f FPS gerados", "%.0f FPS создано"), total - base) : none, pal::Text, pal::Text2 },
            { 3, navName[3][li], reducing ? Led::Green : Led::Red, latencyValid ? StrFmt("%.1f ms", latency.system) : reducing && reducerName != nullptr ? std::string(reducerName) : std::string(offText),
              latencyValid ? IlionTheme::LatencyLevel(latency.system) : pal::Text, reducing ? std::string(reducerName != nullptr ? reducerName : Tr("On")) : std::string(offText),
              latencyValid ? Lx("ILION latency", "Latencia ILION", "Latência ILION", "Задержка ILION") : Lx("Not measured", "Sin medir", "Sem medir", "Не измерено"), pal::Text, pal::Text2 },
            { 5, Lx("Screen", "Pantalla", "Tela", "Экран"), std::nullopt, total > 0.0 ? StrFmt("%.0f FPS", total) : none, total > 0.0 ? IlionTheme::FpsBand(total) : pal::Text2,
              std::string(Lx("1% low  ", "1 % bajo  ", "1% baixo  ", "1% мин.  ")) + (low1 > 0.0 ? StrFmt("%.0f", low1) : none), ft > 0.0 ? StrFmt(Lx("%.1f ms per frame", "%.1f ms por fotograma", "%.1f ms por quadro", "%.1f мс на кадр"), ft) : none,
              low1 > 0.0 ? IlionTheme::FpsBand(low1) : pal::Text2, pal::Text2 },
        };
        constexpr float top = 76.f, tall = 134.f, between = 44.f;
        const float width = (x1 - x0 - between * 4) / 5.f;
        for (int i = 0; i < 5; i++)
        {
            const Link& l = links[i];
            const ImVec2 p(x0 + i * (width + between), top), q(p.x + width, top + tall);
            ImGui::PushID("chain");
            const bool hov = pick(l.section, p, q), sel = section == l.section;
            ImGui::PopID();
            // The one that is open, in black: its colours would not be read there
            dl->AddRectFilled(P(p), P(q), Col(sel ? pal::Text : hov ? pal::PanelHi : pal::Panel), IlionTheme::shellCardRound);
            const auto tone = [&](const ImVec4& colour, float a = 1.f) { return sel ? Mix(pal::Text, IlionTheme::OnAccent, a) : colour; };
            Text(fUi, 19.f, ImVec2(p.x + 20, p.y + 12), tone(pal::Text2, 0.75f), l.name);
            fitted(35.f, 17.f, ImVec2(p.x + 20, p.y + 37), width - 40, tone(l.colour), l.value);
            const float room = width - 40;
            fitted(18.f, 12.f, ImVec2(p.x + 20, p.y + 82), room, tone(l.firstColour, 0.9f), l.first);
            fitted(17.f, 12.f, ImVec2(p.x + 20, p.y + 106), room, tone(l.secondColour, 0.75f), l.second);
            if (l.lamp.has_value())
                LedAt(dl, ImVec2(q.x - 22, p.y + 23), 6.f, l.lamp.value());
            if (i == 4)
                continue;
            const float ax = q.x + 11, ay = top + tall * 0.5f;
            dl->AddLine(P(ax, ay), P(ax + 21, ay), Col(pal::Green), U(2.2f));
            dl->AddLine(P(ax + 14, ay - 7), P(ax + 22, ay), Col(pal::Green), U(2.2f));
            dl->AddLine(P(ax + 14, ay + 7), P(ax + 22, ay), Col(pal::Green), U(2.2f));
        }
    }
    designTop = 226.f;

    // A notice of ILION (a new version, a file of NVIDIA in the way) goes between the chain and the page
    if (state.nvngxIniDetected || (ctx.versionStatus.completed && ctx.versionStatus.updateAvailable && !ctx.versionStatus.latestTag.empty()))
    {
        PushContentStyle();
        ImGui::PushFont(fUi, U(17.f));
        if (BeginArea("##ShellNotices", ImVec2(x0, 220), ImVec2(x1, 262)))
            RenderMainMenuHeaderMessages(ctx);
        ImGui::EndChild();
        ImGui::PopFont();
        PopContentStyle();
        designTop = 268.f;
    }

    // The foot: the machine at the left, the ways out at the right ----------------------------------------------------
    {
        const float y = H - 41, middle = y + 10;
        float x = x0;
        const auto word = [&](const std::string& text, const ImVec4& colour, float after)
        {
            Text(fUi, 17.f, ImVec2(x, y), colour, text.c_str());
            x += Measure(fUi, 17.f, text.c_str()).x + after;
        };
        const auto snapshot = HwTelemetry::Get();
        const bool stale = snapshot.polledTick == 0 || GetTickCount64() - snapshot.polledTick > 5000;
        const auto reading = [&](HwTelemetry::Metric metric) -> const HwTelemetry::Value*
        {
            const auto& v = snapshot.values[metric];
            return !stale && v.valid ? &v : nullptr;
        };
        const auto figure = [&](HwTelemetry::Metric metric, const char* format, const auto& colour)
        {
            const auto* v = reading(metric);
            if (v != nullptr)
                word(StrFmt(format, v->value), colour(v->value), 8.f);
            return v != nullptr;
        };
        const auto plain = [&](float) { return pal::Text; };
        const auto load = [&](float) { return IlionTheme::InfoBlue; };
        word("GPU", pal::Text2, 8.f);
        bool any = figure(HwTelemetry::GpuUsage, "%.0f%%", load);
        any = figure(HwTelemetry::GpuTemp, "%.0f°C", IlionTheme::TempLevel) || any;
        any = figure(HwTelemetry::GpuPower, "%.0fW", plain) || any;
        if (reading(HwTelemetry::GpuHotspot) != nullptr)
        {
            word("hotspot", pal::Text2, 6.f);
            figure(HwTelemetry::GpuHotspot, "%.0f°C", IlionTheme::HotspotLevel);
        }
        if (!any)
            word("-", pal::Text2, 8.f);
        x += 12;
        word("CPU", pal::Text2, 8.f);
        any = figure(HwTelemetry::CpuUsage, "%.0f%%", IlionTheme::LoadLevel);
        any = figure(HwTelemetry::CpuTemp, "%.0f°C", IlionTheme::TempLevel) || any;
        if (!any)
            word("-", pal::Text2, 8.f);
        x += 12;
        word("VRAM", pal::Text2, 8.f);
        const auto *used = reading(HwTelemetry::VramUsed), *all = reading(HwTelemetry::VramTotal);
        word(used == nullptr ? none : StrFmt("%.1f", used->value / 1024.0f) + (all != nullptr ? StrFmt("/%.0f GB", all->value / 1024.0f) : std::string(" GB")),
             used == nullptr ? pal::Text2 : IlionTheme::VramLevel(used->value / 1024.0f), 20.f);
        const MEMORYSTATUSEX& memory = SystemMemory();
        const double usedRam = (double) (memory.ullTotalPhys - memory.ullAvailPhys), allRam = (double) memory.ullTotalPhys;
        word("RAM", pal::Text2, 8.f);
        word(allRam <= 0.0 ? none : StrFmt("%.1f/%.0f GB", usedRam / 1073741824.0, allRam / 1073741824.0), allRam <= 0.0 ? pal::Text2 : IlionTheme::LoadLevel(100.0 * usedRam / allRam), 20.f);
        if (!HeaderGpu().driver.empty())
        {
            word(Lx("Driver", "Driver", "Driver", "Драйвер"), pal::Text2, 8.f);
            word(HeaderGpu().driver, pal::Text, 20.f);
        }

        // The two technologies that have no link in the chain
        const auto nr = NrSwitchStateNow();
        const bool nrWanted = config->DlssNrEnabled.value_or_default(), nrThere = DlssNr::Mochi::FilesPresentSeen();
        const bool rrWanted = rr.install.loaded && IlionOpenRr::GetBool("Enabled", true);
        const auto tech = [&](const char* id, Led led, const char* name, const char* value)
        {
            LedAt(dl, ImVec2(x + 6, middle), 5.5f, led);
            const float from = x;
            x += 19;
            word(name, pal::Text2, 20.f);
            At(from, y - 8);
            ImGui::InvisibleButton(id, Sz(x - from - 14, 36));
            if (ImGui::IsItemHovered())
            {
                ImGui::PushFont(fUi, U(17.f));
                WrappedTooltip("%s: %s", name, value);
                ImGui::PopFont();
            }
        };
        const char* missing = Lx("Not installed", "No instalado", "Não instalado", "Не установлен");
        const char* waiting = Lx("Waiting", "En espera", "Em espera", "Ожидание");
        x += 6;
        tech("##footNr", nr.active ? Led::Green : nrWanted && nrThere ? (nr.ready ? Led::Yellow : Led::Orange) : nrThere ? Led::Red : Led::Off, "Neural R.",
             nr.active ? IlionTheme::Tiles::offOn[1] : !nrThere ? missing : !nrWanted ? offText : nr.ready ? waiting : restartText);
        tech("##footRr", rrOn ? Led::Green : rrWanted ? Led::Yellow : rr.install.loaded ? Led::Red : Led::Off, "Ray R.",
             rrOn ? IlionTheme::Tiles::offOn[1] : !rr.install.loaded ? missing : rrWanted ? waiting : offText);

        // At the right: the language, TOCHKA, and the words that lead somewhere
        PushContentStyle();
        ImGui::PushFont(fUi, U(15.f));
        if (BeginArea("##ShellLanguage", ImVec2(x1 - 142, H - 52), ImVec2(x1, H - 8)))
        {
            PushComboStyle();
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, Sz(8.f, 11.f));
            RenderLanguageSelector(config);
            ImGui::PopStyleVar();
            PopComboStyle();
        }
        ImGui::EndChild();
        ImGui::PopFont();
        PopContentStyle();
        float right = x1 - 142 - 18;
        const auto link = [&](const char* id, const char* text)
        {
            const float width = Measure(fUi, 18.f, text).x;
            At(right - width - 8, H - 50);
            const bool pressed = ImGui::InvisibleButton(id, Sz(width + 16, 38));
            const bool hov = ImGui::IsItemHovered();
            Text(fUi, 18.f, ImVec2(right - width, y), hov ? pal::Text : pal::Text2, text);
            if (hov)
                dl->AddRectFilled(P(right - width, H - 18), P(right, H - 16), Col(pal::Green));
            right -= width + 24;
            return pressed;
        };
        if (link("##ShellWiki", "Wiki"))
            ImGui::GetPlatformIO().Platform_OpenInShellFn(ImGui::GetCurrentContext(), "https://github.com/optiscaler/OptiScaler/wiki");
        if (link("##SputnikKey", "Sputnik"))
        {
            config->MenuUiPresentation = std::string("sputnik");
            config->SaveMenuPreferences();
        }
        if (link("##StyleKey", Lx("Style", "Estilo", "Estilo", "Стиль")))
            section = 6; // Personal has the styles
        const float version_ = Measure(fUi, 17.f, version.c_str()).x;
        Text(fUi, 17.f, ImVec2(right - version_, y), pal::Text, version.c_str());
        TochkaLink(x + 4, right - version_ - 14, middle, 34, 17.f, pal::Text2, pal::Text);
    }
}
