// ILION: the Compact presentation: the Industrial pages (or Clean Olive's) in a window of one column. Included inside
// RenderIlionShell after the pages it shares.

    // ILION dev.73: the Compact presentation. A window of its own size with tabs above; every control is the one the
    // Full presentation draws (the functions above, the module tabs, the cards), only arranged in one column. The
    // technical information goes to its last tab, Diagnostics. Nothing here changes a setting by itself
    if (compact)
    {
        constexpr float CW = kCompactW, CH = kCompactH;
        static int compactSection = 0;
        static int compactSub[kSectionCount] = {};
        if (compactSection < 0 || compactSection >= kSectionCount)
            compactSection = 0;
        if (tabAsked && section != kCommunitySection && section != kGpuTuningSection)
        {
            compactSection = section;
            compactSub[section] = subTab[section];
        }
        // A module of the sub-section kind: from Frame Gen on

        // The Advisor's facts once a frame, as the Full header gathers them (the header is not drawn here)
        advisorUpdate();

        // Top bar: brand, version and the way back to the Full presentation
        dl->AddRectFilled(P(0, 0), P(CW, 58), Col(Mix(pal::Bg, ImVec4(0, 0, 0, 1), 0.35f)), U(6.0f), ImDrawFlags_RoundCornersTop);
        dl->AddLine(P(0, 58), P(CW, 58), Col(pal::Line));
        Text(fBrand, 30.f, ImVec2(16, 10), pal::Green, "ILION");
        const float brandW = Measure(fBrand, 30.f, "ILION").x;
        Text(fUi, 13.f, ImVec2(16 + brandW + 10, 24), pal::Dim, (std::string("v") + BuildInfo::IlionVersion()).c_str());
        {
            const char* toFull = Lx("Full view", "Vista completa", "Vista completa", "Полный вид");
            const float fw = Measure(fUi, 15.f, toFull).x + 30;

            // ILION v1.4.1: the GPU (in its maker's colour) and its driver, as in the Full header, left of the button;
            // only when they don't reach the version
            const auto& gpuHeader = HeaderGpu();
            std::vector<std::vector<HeaderPiece>> facts;
            if (!gpuHeader.name.empty())
                facts.push_back({ { "GPU ", pal::Text2 }, { gpuHeader.name, gpuHeader.colour } });
            if (!gpuHeader.driver.empty())
                facts.push_back({ { std::string(Lx("Driver ", "Driver ", "Driver ", "Драйвер ")), pal::Text2 }, { gpuHeader.driver, pal::Text } });
            const float factsRight = CW - 16 - fw - 20;
            const float versionEnd = 16 + brandW + 10 + Measure(fUi, 13.f, (std::string("v") + BuildInfo::IlionVersion()).c_str()).x;
            float factsLeft = factsRight;
            if (!facts.empty() && HeaderFacts(fUi, 15.f, factsRight, 20, 19, 39, facts, false) > versionEnd + 20)
                factsLeft = HeaderFacts(fUi, 15.f, factsRight, 20, 19, 39, facts, true);
            TochkaLink(versionEnd + 8, factsLeft - 8, 29, 30, 15.f, pal::Yellow, pal::Text); // ILION 1.5.5

            At(CW - 16 - fw, 9);
            if (Button("##CompactToFull", toFull, ImVec2(fw, 40), false, pal::Green, 15.f))
            {
                config->MenuUiPresentation = std::string("full");
                config->SaveMenuPreferences();
            }
        }

        // Tabs: the modules, with the names of the whole window
        {
            const float gap = 4.f;
            constexpr int compactTabs = static_cast<int>(std::size(kNavOrder)) - 1; // the community is not part of Compact
            const float tabW = std::floor((CW - 24 - gap * (compactTabs - 1)) / compactTabs);
            int slot = 0;
            for (const int i : kNavOrder)
            {
                if (i == kCommunitySection)
                    continue;
                const int at = slot++;
                const ImVec2 p(12 + at * (tabW + gap), 66), q(12 + at * (tabW + gap) + tabW, 134);
                const char* caps = kSections[i].caps[li];
                At(p.x, p.y);
                ImGui::PushID(200 + i);
                if (ImGui::InvisibleButton("cnav", Sz(q.x - p.x, q.y - p.y)))
                    compactSection = i;
                const bool hov = ImGui::IsItemHovered();
                if (hov)
                {
                    ImGui::PushFont(fUi, U(16.f));
                    ImGui::SetTooltip("%s", kSections[i].name[li]);
                    ImGui::PopFont();
                }
                ImGui::PopID();

                const bool sel = compactSection == i;
                const ImVec4 top = sel ? ImVec4(0.11f, 0.075f, 0.04f, 1) : (hov ? pal::PanelHi : pal::Panel);
                const ImVec4 bottom = Mix(top, ImVec4(0, 0, 0, 1), 0.4f);
                dl->AddRectFilledMultiColor(P(p), P(q), Col(top), Col(top), Col(bottom), Col(bottom));
                dl->AddRect(P(p), P(q), Col(sel ? pal::Orange : pal::Line), U(5.f), 0, sel ? U(2.f) : 1.f);
                const ImU32 ic = Col(sel ? pal::Orange : (hov ? pal::Text : pal::Text2));
                Icon(IconOf(i), ImVec2((p.x + q.x) * 0.5f, p.y + 24), 26.f, ic);
                float fs = 13.f;
                while (fs > 9.f && Measure(fUi, fs, caps).x > tabW - 6)
                    fs -= 1.f;
                const ImVec2 ts = Measure(fUi, fs, caps);
                Text(fUi, fs, ImVec2((p.x + q.x - ts.x) * 0.5f, p.y + 46), sel ? pal::Orange : pal::Text, caps);
                if (sectionLed[i] != Led::Off)
                    LedAt(dl, ImVec2(q.x - 9, p.y + 9), 3.5f, sectionLed[i]);
            }
        }

        const bool compactModule = compactSection >= 2;
        // Sub-sections of the module, as in Full (pinned cards are not in Clean Olive)
        float top = 144;
        int shown[8];
        int shownCount = 0;
        if (compactModule)
        {
            for (int k = 0; k < subCount && shownCount < 8; k++)
            {
                if ((olive && strcmp(subs[k].tab, "Custom") == 0) || subs[k].layout == &lReadings || subs[k].layout == &lMeters) // both are in their pages
                    continue;
                if (subs[k].section == compactSection && tabVisible(tabIndex(subs[k].tab)))
                    shown[shownCount++] = k;
            }
            if (shownCount > 0 && std::none_of(shown, shown + shownCount, [&](int k) { return k == compactSub[compactSection]; }))
                compactSub[compactSection] = shown[0];

            if (shownCount > 1)
            {
                const float each = (CW - 24 - gapI * 0.5f * (shownCount - 1)) / shownCount;
                for (int n = 0; n < shownCount; n++)
                {
                    const int k = shown[n];
                    const char* label = subs[k].name[li];
                    At(12 + n * (each + gapI * 0.5f), top);
                    ImGui::PushID(300 + k);
                    if (Button("##csub", label, ImVec2(each, 36), compactSub[compactSection] == k, pal::Yellow, IlionTheme::Tiles::FitSize(fUi, U(16.f), U(12.f), U(each - 14.f), label) / U(1.f)))
                        compactSub[compactSection] = k;
                    ImGui::PopID();
                }
                top += 36 + gapI;
            }
        }

        // The ReShade panel belongs to its sub-section, as in Full
        if (!(compactSection == 4 && shownCount > 0 && compactSub[4] == subReShade))
        {
            reshadePanelOpen = false;
            reshadePanelAmount = 0.0f;
        }

        // Content: the pages of the whole window, arranged in this width
        const ImVec2 pa(12, top), pb(CW - 12, CH - 64);
        if (compactSection == 0)
        {
            // Home: the game and the news, the settings of the modules, what is turned on and off, and what works now
            const float width = (pb.x - pa.x - gapI) * 0.5f, news = 142.f, info = 118.f, row = (pb.y - pa.y - news - info - gapI * 6.f) / 5.f;
            const float tiles = pa.y + news + gapI, switches = tiles + (row + gapI) * 3.f, state_ = pb.y - info;
            {
                std::string api = ApiName(state.api);
                if (IdentifyGpu::gameUsesDxvk())
                    api += " (DXVK)";
                else if (IdentifyGpu::gameUsesVkd3dProton())
                    api += " (VKD3D)";
                const double ft = ctx.frameTime;
                const bool measured = std::isfinite(ft) && ft > 0.0;
                const std::string game = !state.gameName.empty() ? state.gameName : state.gameExe;
                FactBox(pa, ImVec2(pa.x + width, pa.y + news), Lx("Current game", "Juego actual", "Jogo atual", "Текущая игра"),
                        { { Lx("Game", "Juego", "Jogo", "Игра"), game.empty() ? std::string("-") : game, pal::Text, Led::Off },
                          { "ILION", StrFmt("%s, %s", Lx("active", "activo", "ativo", "активен"), api.c_str()), pal::Green, Led::Green },
                          { "FPS", measured ? StrFmt("%.0f, %.1f ms", 1000.0 / ft, ft) : std::string("-"), measured ? IlionTheme::FpsBand(1000.0 / ft) : pal::Text2, Led::Off } });
            }
            HomePanel::Draw(dl, P(pa.x + width + gapI, pa.y), P(pb.x, pa.y + news), ctx.frameTime);
            TilePage("##cHome", ImVec2(pa.x, tiles), ImVec2(pb.x, switches - gapI), HomeTiles, 3, true);
            TilePage("##cHomeSwitches", ImVec2(pa.x, switches), ImVec2(pb.x, state_ - gapI),
                     [&]()
                     {
                         // Each one under the column of its module
                         HomeSwitch(swColour);
                         FgSwitchBlock([&]() { FgPart(1); });
                         IlionTheme::Tiles::page.group = Lx("LATENCY", "LATENCIA", "LATÊNCIA", "ЗАДЕРЖКА");
                         IlionTheme::Tiles::Only({ "##llInput" });
                         RenderLowLatencySettings(ctx);
                         IlionTheme::Tiles::Only({});
                         IlionTheme::Tiles::page.group.clear();
                         HomeSwitch(swNeural);
                         HomeSwitch(swOverlay);
                         VsyncBlock();
                     },
                     3);
            // What works now: one line of each module and its figure
            const bool on = upscalerOn && feature != nullptr, sized = on && feature->RenderWidth() > 0;
            const auto fgNow = FgLines(false);
            IlionLatency::MenuWants();
            const auto latency = IlionLatency::Get(LatencyReducerId());
            const bool valid = state.swapchainApi == DX12 && latency.valid && latency.system >= 0.0;
            const auto output = InputCommon::active_output();
            const bool reducing = InputCommon::low_latency_on() && output != LowLatencyMode::None;
            FactBox(ImVec2(pa.x, state_), pb, Lx("State", "Estado", "Estado", "Состояние"),
                    { { Lx("Upscaler", "Escalador", "Upscaler", "Апскейлер"), RayUpscales() ? std::string("Ray Reconstruction") : on || upscalerIdle ? UpscalerLabel(feature) : std::string(Tr("None")), on || RayUpscales() ? IlionTheme::InfoGold : pal::Text2, on || RayUpscales() ? Led::Green : upscalerIdle ? Led::Yellow : Led::Off },
                      { Lx("Resolution", "Resolución", "Resolução", "Разрешение"), sized ? StrFmt("%ux%u  ->  %ux%u", feature->RenderWidth(), feature->RenderHeight(), feature->TargetWidth(), feature->TargetHeight()) : std::string("-"), sized ? IlionTheme::InfoCyan : pal::Text2, Led::Off },
                      fgNow[2], fgNow[3],
                      { Lx("Method in use", "Método en uso", "Método em uso", "Метод"), IlionLatency::TechText(output),
                        reducing ? pal::Text : pal::Text2, reducing ? Led::Green : output != LowLatencyMode::None ? Led::Yellow : Led::Off },
                      { Lx("ILION latency (estimated)", "Latencia ILION (estimada)", "Latência ILION (estimada)", "Задержка ILION (оценка)"), valid ? StrFmt("%.1f ms", latency.system) : std::string("-"), valid ? IlionTheme::LatencyLevel(latency.system) : pal::Text2, Led::Off } },
                    2);
        }
        else if (compactSection == 1)
        {
            // Upscaling: what is chosen, its settings, the monitor and what the provider can do
            const float whole = pb.y;
            const int resolution = Bars(pa, pb, "upscaling", { Lx("Resolution and output scaling", "Resolución y escalado de salida", "Resolução e escala de saída", "Разрешение и масштаб вывода") });
            const ImVec2 pb(CW - 12, whole - barH - gapI); // the page, over its bar
            static int settings = 4;
            static float provider = 120.f; // what its facts need
            const float chosen = 84.f, options = 40.f + 52.f * std::clamp((settings + 1) / 2, 1, 6);
            const float second = pa.y + chosen + gapI, third_ = second + options + gapI, monitor = pb.y - std::clamp(provider, 84.f, 240.f) - gapI;
            TilePage("##cUp", pa, ImVec2(pb.x, pa.y + chosen),
                     [&]()
                     {
                         const auto catalog = GatherUpscalers(feature);
                         if (upFamily < 0 || upFamily >= FamCount || !OfferedFamily(catalog, upFamily))
                             upFamily = catalog.current >= 0 ? catalog.current : FamFsr4;
                         PilotFor(IsUpscalerActive(feature), false);
                         FamilyBlock(catalog);
                         VariantBlock(catalog);
                         ModelBlock();
                     },
                     3);
            if (resolution == 0)
                ResolutionPage(ImVec2(pa.x, second), pb);
            else
            {
            SheetPage("##cUpSettings", ImVec2(pa.x, second), ImVec2(pb.x, second + options), Lx("Upscaler settings", "Ajustes del escalador", "Ajustes do upscaler", "Настройки апскейлера"),
                      Lx("This upscaler has no settings of its own now", "Este escalador no tiene ajustes propios ahora", "Este upscaler não tem ajustes próprios agora", "Сейчас у апскейлера нет своих настроек"),
                      [&]()
                      {
                          shellHidesSelector = true;
                          skipSectionTitle = "Upscalers";
                          shellHidesUpscalerDiag = true;
                          IlionTheme::Tiles::Never({ "FSR4 Model" }); // above
                          RenderUpscalerStateMessage(ctx);
                          if (IsUpscalerActive(feature))
                              RenderActiveUpscalerSettings(ctx);
                          IlionTheme::Tiles::Never({});
                          RescanRow();
                          skipSectionTitle = nullptr;
                          shellHidesSelector = false;
                          shellHidesUpscalerDiag = false;
                          settings = IlionTheme::Tiles::page.index;
                      },
                      settings > 1 ? 2 : 1);
            FlowBox("##CompactUpMonitor", ImVec2(pa.x, third_), ImVec2(pb.x, monitor), Lx("Upscaling monitor", "Monitor de escalado", "Monitor de escala", "Монитор масштабирования"),
                    [&]()
                    {
                    const bool running = upscalerOn || upscalerIdle;
                    {
                        const ImVec2 p = ImGui::GetCursorScreenPos();
                        const float h = ImGui::GetTextLineHeight();
                        ShellLedAt(ImGui::GetWindowDrawList(), ImVec2(p.x + h * 0.5f, p.y + h * 0.5f), h * 0.24f, sectionLed[1]);
                        ImGui::Dummy(ImVec2(h, h));
                    }
                    ImGui::SameLine(0, U(6));
                    ImGui::PushFont(fUi, U(20.f));
                    ImGui::TextColored(Tone(running ? pal::Yellow : pal::Text2), "%s",
                                       running ? UpscalerLabel(feature).c_str()
                                       : RayUpscales() ? "Ray Reconstruction \xC2\xB7 OpenRR"
                                               : Lx("No upscaler is running", "Ningún escalador en ejecución", "Nenhum upscaler em execução", "Апскейлер не работает"));
                    ImGui::PopFont();

                    if (running)
                    {
                        const auto v = feature->Version();
                        ImGui::TextColored(Tone(pal::Text2), "%s  ·  %s %u.%u.%u  ·  %s",
                                           upscalerOn ? Lx("Running", "En ejecución", "Em execução", "Работает") : Lx("Paused", "En pausa", "Em pausa", "Пауза"),
                                           Lx("version", "versión", "versão", "версия"), v.major, v.minor, v.patch, ApiName(state.api));

                        if (feature->RenderWidth() > 0)
                        {
                            const float factor = (float) feature->TargetWidth() / feature->RenderWidth();
                            ImGui::TextColored(Tone(pal::Text), "%ux%u", feature->RenderWidth(), feature->RenderHeight());
                            ImGui::SameLine(0, U(8));
                            ImGui::TextColored(Tone(pal::Text2), "->");
                            ImGui::SameLine(0, U(8));
                            ImGui::TextColored(Tone(pal::Yellow), "%ux%u", feature->TargetWidth(), feature->TargetHeight());
                            ImGui::TextColored(Tone(pal::Text2), "%s %.2fx  ·  %.0f%% %s", Lx("Factor", "Factor", "Fator", "Коэффициент"), factor,
                                               100.0f / (factor * factor),
                                               Lx("of the pixels rendered", "de los píxeles renderizados", "dos pixels renderizados", "пикселей отрисовано"));
                        }

                        // The upscaler's GPU time, as OptiScaler measures it: its average and the last frames
                        static float graph[120];
                        int count = 0;
                        double sum = 0.0;
                        int valid = 0;
                        const auto& times = state.upscaleTimes;
                        for (size_t k = times.size() > 120 ? times.size() - 120 : 0; k < times.size(); k++)
                        {
                            graph[count++] = (float) (std::max)(0.0, (double) times[k]);
                            if (times[k] > 0.0 && k + 60 >= times.size())
                            {
                                sum += times[k];
                                valid++;
                            }
                        }
                        if (valid > 0 && state.UpscalerTimed())
                        {
                            ImGui::TextColored(Tone(pal::Text2), "%s", Lx("Upscaler time", "Tiempo del escalador", "Tempo do upscaler", "Время апскейлера"));
                            ImGui::SameLine(0, U(8));
                            ImGui::TextColored(Tone(pal::Green), "%.2f ms", sum / valid);
                            float peak = 0.0f;
                            for (int k = 0; k < count; k++)
                                peak = (std::max)(peak, graph[k]);
                            ImGui::PushStyleColor(ImGuiCol_PlotLines, Tone(pal::Green));
                            ImGui::PushStyleColor(ImGuiCol_FrameBg, Tone(ImVec4(0, 0, 0, 0.25f)));
                            ImGui::PlotLines("##CompactUpTimes", graph, count, 0, nullptr, 0.0f, (std::max)(0.1f, peak * 1.2f), ImVec2(-1.0f, (std::max)(U(30.f), ImGui::GetContentRegionAvail().y - U(8.f))));
                            ImGui::PopStyleColor(2);
                        }
                        else
                            ImGui::TextDisabled("%s", Lx("Upscaler time: not measured", "Tiempo del escalador: sin medir", "Tempo do upscaler: sem medição",
                                                         "Время апскейлера: не измерено"));
                    }
                    });
            FlowBox("##CompactUpFacts", ImVec2(pa.x, monitor + gapI), pb, Lx("Active provider", "Proveedor activo", "Provedor ativo", "Активный поставщик"),
                    [&]()
                    {
                if (IsUpscalerActive(feature))
                {
                    const auto catalog = GatherUpscalers(feature);
                    const UpscalerVariant* running = nullptr;
                    for (const auto& v : catalog.variants)
                        if (v.status.active && running == nullptr)
                            running = &v;
                    for (const auto& v : catalog.variants)
                        if (v.status.loaded && running == nullptr)
                            running = &v;

                    std::vector<std::pair<Led, std::string>> facts;
                    if (running != nullptr)
                    {
                        const IlionUpscalers::Entry* entry = running->entry;
                        const bool hot = running->vkDriver || running->backend != Upscaler::Reset || running->ffxIndex >= 0 ||
                                         (entry != nullptr && IlionUpscalers::SwitchesAsFfx(*entry));
                        if (hot)
                            facts.push_back({ Led::Green, Lx("Switches while the game runs.", "Se cambia en caliente, con el juego en marcha.",
                                                             "Troca a quente, com o jogo em execução.", "Переключается на лету, во время игры.") });
                        else if (entry != nullptr && entry->kind == IlionUpscalers::Kind::D4r)
                            facts.push_back({ Led::Orange, Lx("d4r is loaded when the game starts: changing it needs a restart.",
                                                              "d4r se carga al iniciar el juego: cambiarlo requiere reiniciar.",
                                                              "O d4r é carregado ao iniciar o jogo: trocá-lo exige reiniciar.",
                                                              "d4r загружается при запуске игры: для смены нужен перезапуск.") });
                        if (entry != nullptr && IlionUpscalers::SwitchesAsFfx(*entry) && state.api != DX12)
                            facts.push_back({ Led::Green, Lx("Runs through OptiScaler's DirectX 12 interop.", "Funciona a través del interop DirectX 12 de OptiScaler.",
                                                             "Funciona pelo interop DirectX 12 do OptiScaler.", "Работает через интероп DirectX 12 OptiScaler.") });
                        if (entry != nullptr && entry->kind == IlionUpscalers::Kind::Provider)
                            facts.push_back({ Led::Off, entry->key == L"FSR4/AMD driver"
                                                            ? Lx("AMD driver dll, used from the installed driver.", "DLL del driver de AMD, usada desde el driver instalado.",
                                                                 "DLL do driver da AMD, usada a partir do driver instalado.", "DLL драйвера AMD из установленного драйвера.")
                                                            : Lx("Copy of an AMD driver dll in an ILION folder.", "Copia de una DLL del driver de AMD en una carpeta de ILION.",
                                                                 "Cópia de uma DLL do driver da AMD numa pasta do ILION.", "Копия DLL драйвера AMD в папке ILION.") });
                        if (entry != nullptr && entry->family == IlionUpscalers::Family::HelixSR && entry->hlx)
                            facts.push_back({ Led::Green, Lx("HLX FSR 4, identified by its file; ILION checks that it is the dll running.",
                                                             "HLX FSR 4, identificado por su archivo; ILION comprueba que es la DLL en ejecución.",
                                                             "HLX FSR 4, identificado pelo arquivo; o ILION verifica que é a DLL em execução.",
                                                             "HLX FSR 4, опознан по файлу; ILION проверяет, что работает именно эта DLL.") });
                        if (entry != nullptr && entry->forwardsToAmd)
                            facts.push_back({ Led::Off, Lx("AMD's FSR is next to it; ILION starts HelixSR's own provider.",
                                                           "El FSR de AMD está a su lado; ILION inicia el proveedor propio de HelixSR.",
                                                           "O FSR da AMD está ao lado; o ILION inicia o provedor próprio do HelixSR.",
                                                           "Рядом FSR от AMD; ILION запускает собственный провайдер HelixSR.") });
                    }

                    {
                        for (const auto& [led, text] : facts)
                        {
                            const ImVec2 p = ImGui::GetCursorScreenPos();
                            const float h = ImGui::GetTextLineHeight();
                            ShellLedAt(ImGui::GetWindowDrawList(), ImVec2(p.x + h * 0.5f, p.y + h * 0.5f), h * 0.22f, led);
                            ImGui::Dummy(ImVec2(h, h));
                            ImGui::SameLine(0, U(6));
                            ImGui::PushStyleColor(ImGuiCol_Text, Tone(pal::Text2));
                            ImGui::TextWrapped("%s", text.c_str());
                            ImGui::PopStyleColor();
                        }
                    }

                    // ILION dev.78: the dll of the implementation that runs, on one discreet line: its file name and file
                    // version as the catalogue reads them (the whole path and the checks are in Diagnostics)
                    if (running != nullptr)
                    {
                        std::string dll;
                        if (running->entry != nullptr)
                        {
                            dll = wstring_to_string(std::filesystem::path(running->entry->path).filename().wstring());
                            if (!running->entry->fileVersion.empty())
                                dll += "  ·  " + running->entry->fileVersion;
                        }
                        else if (!running->custom.empty())
                            dll = "Plugin " + running->custom;
                        else if (running->backend != Upscaler::Reset || running->ffxIndex >= 0 || running->vkDriver)
                            dll = Lx("Built into OptiScaler", "Integrado en OptiScaler", "Integrado ao OptiScaler", "Встроен в OptiScaler");
                        else
                            dll = Lx("AMD's FSR dll next to OptiScaler, or the game's own", "DLL de FSR de AMD junto a OptiScaler, o la del juego",
                                     "DLL do FSR da AMD junto ao OptiScaler, ou a do jogo", "DLL FSR от AMD рядом с OptiScaler или игровая");
                        ImGui::Spacing();
                        ImGui::TextColored(Tone(pal::Dim), "DLL");
                        ImGui::SameLine(0, U(8));
                        ImGui::PushStyleColor(ImGuiCol_Text, Tone(pal::Text2));
                        ImGui::TextWrapped("%s", dll.c_str());
                        ImGui::PopStyleColor();
                    }
                }

                        provider = ImGui::GetCursorPosY() / U(1.f) + 56.f;
                    });
            }
        }
        else if (shownCount > 0)
        {
            const Sub& sub = subs[compactSub[compactSection]];
            IlionTheme::drawnPage = sub.name[0];
            if (!IndustrialPage(sub, pa, pb))
                tabPanel(tabIndex(sub.tab), pa, pb, "##CompactTab", sub.layout, sub.flow);
        }
        else
        {
            PanelRect(pa, pb);
            At(pa.x + 18, pa.y + 18);
            Label(Lx("Nothing to show in this section for this game.", "Nada que mostrar en esta sección para este juego.", "Nada a mostrar nesta seção para este jogo.", "В этом разделе для этой игры ничего нет."), pal::Text2, 16.f);
        }

        // Footer: save, close and the state of the last change
        At(16, CH - 52);
        if (Button("##CompactSave", Tr("Save Settings"), ImVec2(160, 40), false, pal::Green, 15.f))
            SaveSettingsNow();
        DrawSaveFlash();
        At(CW - 16 - 130, CH - 52);
        if (Button("##CompactClose", Tr("Close"), ImVec2(130, 40), false, pal::Green, 15.f))
            CloseMainMenu(io);
        ApplyState(ImVec2(192, CH - 42), CW - 16 - 130 - 16 - 192); // between the two keys

        ImGui::End();
        ImGui::PopStyleColor(2);
        return;
    }
