// ILION designs: the pages of the new designs. One idea per block, every block of a page the same size, the whole
// page filled from edge to edge. What works and what doesn't is said by the information panel, not here. The complete
// cards of the published interface come back with Status > Compatibility > Expert settings, so no option is lost.
// Included inside RenderIlionShell, before its sections.

    IlionTheme::Tiles::page.u = IlionShell::U(1.f);
    IlionTheme::Tiles::page.text = fUi;
    IlionTheme::Tiles::page.bold = fBold;

    // The backend that runs, which the complete Upscaling page reads when it is drawn: the model and every change that
    // makes the upscaler again need it
    if ((design != 0 || framed) && IsUpscalerActive(feature))
        GetCurrentBackendInfo(state.api, currentBackend, &currentBackendName);

    IlionTheme::Tiles::page.alias = {
        { "FG Input", Lx("Input", "Entrada", "Entrada", "Вход") },
        { "FG Output", Lx("Generator", "Generador", "Gerador", "Генератор") },
        { "FG Nvngx", Lx("Generator", "Generador", "Gerador", "Генератор") },
        { "Fix broken visuals", Lx("Fix broken picture", "Corregir imagen rota", "Corrigir imagem quebrada", "Исправить картинку") },
        { "Auto Exposure", Lx("Auto exposure", "Autoexposición", "Autoexposição", "Автоэкспозиция") },
        { "Disable Reactive Mask", Lx("No reactive mask", "Sin máscara reactiva", "Sem máscara reativa", "Без реактивной маски") },
        { "FG Overlap", Lx("Frame overlap", "Solapar fotogramas", "Sobrepor quadros", "Перекрытие кадров") },
        { "FG Nvngx Replacement", Lx("Replacement", "Sustituto", "Substituto", "Замена") },
        { "Enable Neural Rendering", "Neural Rendering" },
        { "FPS Overlay Enabled", "Overlay" },
        { "Overlay Position", Lx("Position", "Posición", "Posição", "Положение") },
        { "Overlay Type", Lx("Type", "Tipo", "Tipo", "Тип") },
        { "Background Alpha", Lx("Background", "Fondo", "Fundo", "Фон") },
        { "1% low (last 300 frames)", Lx("1% low", "1 % bajo", "1% baixo", "1% мин.") },
        { "Force Anisotropic Filtering", Lx("Anisotropic filter", "Filtro anisotrópico", "Filtro anisotrópico", "Анизотропия") },
        { "Maximum multiplier##dmfg", Lx("Highest multiplier", "Multiplicador máximo", "Multiplicador máximo", "Макс. множитель") },
        { "Generated frame size (%)##ExtFg", Lx("Generated size", "Tamaño generado", "Tamanho gerado", "Размер кадра") },
    };

    // A page of blocks between two corners
    const auto TilePage = [&](const char* id, ImVec2 p, ImVec2 q, const auto& draw, int columns = 0, bool byColumn = false,
                              std::initializer_list<const char*> panels = {})
    {
        if (design == 3 && panels.size() > 0)
        {
            IlionTheme::Tiles::explainNext = true; // its rows have room to say what they do
            IlionTheme::Tiles::tipPage = id;
        }
        PushContentStyle();
        ImGui::PushFont(fUi, U(18.f));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
        const bool open = BeginArea(id, p, q);
        ImGui::PopStyleVar();
        if (open)
        {
            ImGui::PushStyleVar(ImGuiStyleVar_DisabledAlpha, 0.75f); // what can't be used now is still read
            {
                IlionTheme::Tiles::Grid grid("##grid", P(p), P(q), columns, byColumn, panels);
                draw();
            }
            ImGui::PopStyleVar();
        }
        ImGui::EndChild();
        ImGui::PopFont();
        PopContentStyle();
        IlionTheme::Tiles::tipPage.clear();
    };

    // OpenRR's Ray Reconstruction upscales by itself: the technology chosen waits until the game stops using it
    const auto rayNow = IlionOpenRr::Get();
    const bool rayUpscales = !IsUpscalerActive(feature) && rayNow.install.loaded && IlionOpenRr::RrRunning(rayNow.telemetry) && rayNow.telemetry.renderW > 0;

    // The pilots say what is working, not only what is chosen
    const auto PilotFor = [&](bool working, bool wanted) { IlionTheme::Tiles::Pilot(working ? IlionTheme::PilotOn : wanted ? pal::Yellow : IlionTheme::PilotOff); };
    const auto LatencyModeBlock = [&]()
    {
        const bool reducing = InputCommon::low_latency_on() && InputCommon::active_output() != LowLatencyMode::None;
        IlionTheme::Tiles::page.chosen = reducing ? IlionTheme::PilotOn : pal::Yellow; // chosen, but nothing reduces now
        DrawLatencyModeSelector();
        IlionTheme::Tiles::page.chosen = IlionTheme::PilotOn;
        IlionTheme::Tiles::page.piloted = false;
    };
    const auto FgSwitchBlock = [&](const auto& part)
    {
        const auto fgNow = IlionDynamicMfg::Get();
        const bool generating = fgNow.multiplier > 1 && !fgNow.backendError && !fgNow.notPresented &&
                                (fgNow.gen == IlionDynamicMfg::Gen::Confirmed || fgNow.gen == IlionDynamicMfg::Gen::Detected);
        if (generating)
            IlionTheme::Tiles::Pilot(IlionTheme::PilotOn);
        else if (fgNow.provider != IlionDynamicMfg::Provider::None)
            IlionTheme::Tiles::Pilot(fgNow.backendError || fgNow.notPresented ? IlionTheme::PilotOff : pal::Yellow);
        part();
        IlionTheme::Tiles::page.piloted = false;
    };

    // FSR 2 is only offered while it is the one in use (Vulkan starts with it)
    const auto OfferedFamily = [&](const auto& catalog, int family) { return catalog.present[family] && (family != FamFsr2 || catalog.current == FamFsr2); };

    // Blocks used by more than one page ------------------------------------------------------------------------------
    const auto FamilyBlock = [&](const auto& catalog)
    {
        static const int order[] = { FamFsr4, FamHelix, FamDlss4, FamXess, FamFsr31, FamFsr2, FamFfx };
        IlionTheme::Tiles::Name(Lx("Technology", "Tecnología", "Tecnologia", "Технология"));
        ImGui::BeginDisabled(FfxApiProxy::SrSwitchLocked());
        if (IlionTheme::BeginCombo("##TileFamily", familyNames[upFamily]))
        {
            for (const int family : order)
                if (OfferedFamily(catalog, family) && ImGui::Selectable(familyNames[family], family == upFamily))
                    upFamily = family;
            ImGui::EndCombo();
        }
        ImGui::EndDisabled();
    };

    const auto VariantBlock = [&](const auto& catalog)
    {
        std::string preview = Lx("Choose one", "Elige una", "Escolha uma", "Выберите");
        int best = 0;
        for (const auto& v : catalog.variants)
        {
            const int value = v.family != upFamily ? 0 : v.status.active ? 3 : v.status.loaded ? 2 : v.status.selected ? 1 : 0;
            if (value > best)
            {
                best = value;
                preview = v.shortName.empty() ? v.name : v.shortName;
            }
        }
        IlionTheme::Tiles::Name(Lx("Version", "Versión", "Versão", "Версия"));
        ImGui::BeginDisabled(FfxApiProxy::SrSwitchLocked());
        if (IlionTheme::BeginCombo("##TileVariant", preview.c_str()))
        {
            UpscalerVariantItems(catalog, upFamily, false);
            ImGui::EndCombo();
        }
        ImGui::EndDisabled();
    };

    // The FSR 4 network. Without an upscaler running it can be chosen as well: it is kept for when the game starts it
    const auto ModelBlock = [&]()
    {
        const int before = IlionTheme::Tiles::page.index;
        const char* title = Lx("Model", "Modelo", "Modelo", "Модель");
        if (IsUpscalerActive(feature))
        {
            IlionTheme::Tiles::Only({ "FSR4 Model" });
            RenderFsr4ModelControls(currentBackend, feature, ctx.menuResScale);
            IlionTheme::Tiles::Only({});
        }
        else if (upFamily == FamFsr4 && state.api != Vulkan)
        {
            if (const auto models = FSR4Models::SelectableModels(FfxApiProxy::Dx12Module_SR()); !models.empty())
            {
                auto& chosen = config->Fsr4Model;
                IlionTheme::Tiles::Name(title);
                if (IlionTheme::BeginCombo("##TileModel", chosen.has_value() ? FSR4Models::Name(chosen.value()) : Tr("Automatic")))
                {
                    if (ImGui::Selectable(Tr("Automatic"), !chosen.has_value()))
                        chosen.reset();
                    for (const auto model : models)
                        if (ImGui::Selectable(FSR4Models::Name(model), chosen.has_value() && chosen.value() == model))
                            chosen = model;
                    ImGui::EndCombo();
                }
            }
        }
        if (IlionTheme::Tiles::page.index != before)
            return;
        IlionTheme::Tiles::Name(title);
        TileUnavailable(rayUpscales ? "Ray Reconstruction" : upFamily == FamFsr4 && !IsUpscalerActive(feature) ? Lx("When the game upscales", "Cuando el juego escale", "Quando o jogo escalar", "Когда игра масштабирует")
                                                                         : Lx("Only one", "Modelo único", "Modelo único", "Единственная"));
    };

    const auto SharpenMethodBlock = [&]()
    {
        IlionTheme::Tiles::page.forced = Lx("Sharpness", "Nitidez", "Nitidez", "Резкость");
        if (IsUpscalerActive(feature))
        {
            IlionTheme::Tiles::Only({ "Method" });
            RenderActiveImageSettings(ctx);
            IlionTheme::Tiles::Only({});
        }
        else
            TileUnavailable(Lx("Needs an active upscaler", "Con un escalador activo", "Com um upscaler ativo", "Нужен активный апскейлер"));
    };

    // The strength of the sharpness: moving it takes it from the game (Override), its left end gives it back
    const auto SharpenStrengthBlock = [&]()
    {
        IlionTheme::Tiles::Name(Lx("Sharpness strength", "Intensidad de nitidez", "Intensidade da nitidez", "Сила резкости"));
        const bool own = config->OverrideSharpness.value_or_default();
        float strength = own ? config->Sharpness.value_or_default() : 0.0f;
        ImGui::BeginDisabled(!IsUpscalerActive(feature));
        if (IlionTheme::SliderFloat("##TileSharpness", &strength, 0.0f, 1.0f, own ? "%.2f" : Lx("Game", "Juego", "Jogo", "Игра")))
        {
            config->OverrideSharpness = strength > 0.0f;
            // As the switch of the complete card: DLSS older than 3 takes it only when it is created
            if (own != (strength > 0.0f) && (currentBackend == Upscaler::DLSS || currentBackend == Upscaler::DLSS_on12) && feature->Version().major < 3)
            {
                state.newBackend = currentBackend;
                MARK_ALL_BACKENDS_CHANGED();
            }
            if (strength > 0.0f)
                config->Sharpness = strength;
        }
        ImGui::EndDisabled();
    };

    // How sharp the distant textures are: moving it takes it from the game, its middle gives it back
    const auto TextureDetailBlock = [&](const char* name = nullptr)
    {
        if (config->MipmapBiasOverride.has_value() && _mipBias == 0.0f)
            _mipBias = config->MipmapBiasOverride.value();
        IlionTheme::Tiles::Name(name != nullptr ? name : Lx("Texture detail", "Detalle de texturas", "Detalhe das texturas", "Детали текстур"));
        IlionTheme::SliderFloat("##TileUpMip", &_mipBias, -5.0f, 5.0f, config->MipmapBiasOverride.has_value() || _mipBias != 0.0f ? "%+.2f" : Lx("Game", "Juego", "Jogo", "Игра"));
        if (ImGui::IsItemDeactivatedAfterEdit())
        {
            if (std::fabs(_mipBias) < 0.05f)
                _mipBias = 0.0f, config->MipmapBiasOverride.reset();
            else
                config->MipmapBiasOverride = _mipBias;
        }
        else if (ImGui::IsItemHovered() && !ImGui::IsItemActive())
            WrappedTooltip("%s", Lx("To the left, sharper distant textures (too much shimmers). To the right, softer. In the middle, as the game has them.",
                                    "A la izquierda, texturas lejanas más nítidas (si te pasas, parpadean). A la derecha, más suaves. En el centro, como las pone el juego.",
                                    "À esquerda, texturas distantes mais nítidas (demais, cintilam). À direita, mais suaves. No centro, como no jogo.",
                                    "Влево — чётче дальние текстуры (слишком — мерцают). Вправо — мягче. В центре — как в игре."));
    };

    const auto VsyncBlock = [&]()
    {
        // Six boxes in a row leave no room for the long words
        const bool brief = framed && section == 0;
        const char* names[] = { Lx("Game", "Juego", "Jogo", "Игра"), brief ? Lx("On", "Sí", "Sim", "Да") : IlionTheme::Tiles::offOn[1], brief ? Lx("Off", "No", "Não", "Нет") : IlionTheme::Tiles::offOn[0] };
        if (state.swapchainApi == Vulkan && state.swapchainInteropApi != SwapchainInteropApi::VkwDx12)
        {
            IlionTheme::Tiles::Name("V-Sync");
            TileUnavailable();
            return;
        }
        const int now = !config->ForceVsync.has_value() ? 0 : config->ForceVsync.value() ? 1 : 2;
        const int picked = IlionTheme::Tiles::Choice("##TileVsync", "V-Sync", names, 3, now);
        if (picked < 0)
            return;
        if (picked == 0)
            config->ForceVsync.reset();
        else
            config->ForceVsync = picked == 1;
        if (state.activeFgOutput == FGOutput::XeFG && state.CurrentFG() != nullptr)
            state.WAR_xefgRequestFGToggle = true; // as the V-Sync card: XeLL
    };

    // The limit just under the refresh rate of a VRR screen, as the calculator of the complete card
    const int screenHz = refreshRate;
    const auto ScreenCap = [&]()
    { return screenHz > 0 ? std::round(std::round(10000.f / (1000.f / (float) screenHz + 0.3f)) / 10.f) : 0.0f; };
    const auto LimitBlock = [&]()
    {
        if (std::isinf(_limitFps))
            _limitFps = config->FramerateLimit.value_or_default();
        const float cap = ScreenCap();
        const std::string key = cap > 0.0f ? StrFmt("%d Hz", screenHz) : std::string();
        IlionTheme::Tiles::page.corner = key;
        IlionTheme::Tiles::Name(Lx("Final FPS limit", "Límite de FPS finales", "Limite de FPS finais", "Лимит итоговых FPS"));
        IlionTheme::SliderFloat("##TileLimit", &_limitFps, 0.0f, (std::max)(240.0f, _limitFps),
                                _limitFps < 0.5f ? Lx("None", "Sin límite", "Sem limite", "Нет") : "%.0f");
        if (ImGui::IsItemDeactivatedAfterEdit())
            config->FramerateLimit = _limitFps < 0.5f ? 0.0f : std::round(_limitFps);
        const bool lit = cap > 0.0f && std::fabs(config->FramerateLimit.value_or_default() - cap) < 0.5f;
        if (IlionTheme::Tiles::Corner("##TileLimitScreen", key.c_str(), lit))
        {
            _limitFps = lit ? 0.0f : cap;
            config->FramerateLimit = _limitFps;
        }
        if (cap > 0.0f && ImGui::IsItemHovered())
            WrappedTooltip(Lx("For a VRR screen (FreeSync, G-Sync): %.0f FPS, just under its %d Hz. Press again to take it off.",
                              "Para una pantalla VRR (FreeSync, G-Sync): %.0f FPS, justo por debajo de sus %d Hz. Púlsalo otra vez para quitarlo.",
                              "Para uma tela VRR (FreeSync, G-Sync): %.0f FPS, logo abaixo dos seus %d Hz. Pressione de novo para tirar.",
                              "Для VRR-экрана (FreeSync, G-Sync): %.0f FPS, чуть ниже его %d Гц. Нажмите ещё раз, чтобы убрать."), cap, screenHz);
    };

    const auto FgSourceBlocks = [&](std::initializer_list<const char*> which)
    {
        IlionTheme::Tiles::Only(which);
        fgSelectorsOnly = true;
        const bool apart = shellFgInstrumentsApart;
        shellFgInstrumentsApart = true;
        RenderFrameGenerationSelection(ctx);
        shellFgInstrumentsApart = apart;
        fgSelectorsOnly = false;
        IlionTheme::Tiles::Only({});
    };
    const auto FgPart = [&](int part)
    {
        fgTilePart = part;
        RenderFgQuickControls(ctx);
        fgTilePart = 3;
    };

    const auto LatencyTechBlocks = [&](std::initializer_list<const char*> which)
    {
        IlionTheme::Tiles::Only(which);
        const int before = IlionTheme::Tiles::page.index;
        if (strcmp(*which.begin(), "##llOutput") == 0)
            IlionTheme::Tiles::page.forced = Lx("Technology", "Tecnología", "Tecnologia", "Технология");
        RenderLowLatencySettings(ctx);
        IlionTheme::Tiles::page.forced.clear();
        IlionTheme::Tiles::Only({});
        for (size_t i = IlionTheme::Tiles::page.index - before; i < which.size(); i++)
        {
            IlionTheme::Tiles::Name(i == 0 ? Lx("Technology", "Tecnología", "Tecnologia", "Технология") : Lx("Input", "Entrada", "Entrada", "Вход"));
            TileUnavailable();
        }
    };

    // A drawn panel: its ground, its title and a line; returns the top of its body
    const auto InfoPanel = [&](ImVec2 p, ImVec2 q, const char* title, const char* note = nullptr)
    {
        if (framed)
        {
            IlionTheme::Tiles::Frame(dl, P(p), P(q), title);
            if (note != nullptr)
                Text(fUi, 15.f, ImVec2(q.x - 15 - Measure(fUi, 15.f, note).x, p.y + 11), pal::Yellow, note);
            return p.y + IlionTheme::Tiles::frameHead;
        }
        dl->AddRectFilled(P(p), P(q), Col(pal::Panel), IlionTheme::shellCardRound);
        Text(fBold, 25.f, ImVec2(p.x + 24, p.y + 16), IlionTheme::Heading(), title);
        if (note != nullptr)
            Text(fUi, 20.f, ImVec2(q.x - 24 - Measure(fUi, 20.f, note).x, p.y + 20), pal::Text2, note);
        dl->AddLine(P(p.x + 24, p.y + 58), P(q.x - 24, p.y + 58), Col(pal::Line), 1.f);
        return p.y + 58.f;
    };
    // One bar of those panels between two heights: name, bar from start to end (0..1) and figure
    const auto BarRow = [&](ImVec2 p, ImVec2 q, const char* name, float from, float to, const ImVec4& colour, const char* figure, float nameWidth)
    {
        const float middle = (p.y + q.y) * 0.5f, left = p.x + nameWidth, right = q.x - 110.f;
        Text(fUi, 21.f, ImVec2(p.x, middle - 11), pal::Text, name);
        dl->AddRectFilled(P(left, middle - 8), P(right, middle + 8), Col(pal::Field), U(8.f));
        if (to > from)
            dl->AddRectFilled(P(left + (right - left) * from, middle - 8), P((std::max)(left + (right - left) * to, left + (right - left) * from + 6.f), middle + 8), Col(colour), U(8.f));
        Text(fBold, 22.f, ImVec2(q.x - Measure(fBold, 22.f, figure).x, middle - 11), to > from ? pal::Text : pal::Text2, figure);
    };

    // Where each frame of the game spends its time: its own low latency marks, never an estimate
    const auto TimingPanel = [&](ImVec2 p, ImVec2 q)
    {
        static TimingData timing {};
        static bool measured = false;
        static double polled = -1.0;
        if (const double now = ImGui::GetTime(); now - polled > 0.5)
        {
            measured = InputCommon::get_timing_data(timing) && timing.timeRange.has_value();
            polled = now;
        }
        const double whole = measured ? timing.timeRange->length / 1000.0 : 0.0;
        const float top = InfoPanel(p, q, Lx("Time of each frame", "Tiempo de cada fotograma", "Tempo de cada quadro", "Время каждого кадра"),
                                    measured ? StrFmt(Lx("%.1f ms in all", "%.1f ms en total", "%.1f ms no total", "%.1f мс всего"), whole).c_str() : nullptr);
        if (!measured)
        {
            fitCentred(fUi, 22.f, 15.f, ImVec2(p.x + 24, (top + q.y) * 0.5f - 13), ImVec2(q.x - 24, (top + q.y) * 0.5f + 13), pal::Text2,
                       Lx("The game sends no low latency marks: nothing to measure", "El juego no envía marcas de baja latencia: no hay nada que medir",
                          "O jogo não envia marcas de baixa latência: nada a medir", "Игра не отправляет метки низкой задержки: измерять нечего"));
            return;
        }
        struct Part
        {
            const char* name;
            const std::optional<TimingEntry>* entry;
            ImVec4 colour;
        };
        std::vector<Part> parts = {
            { Lx("Game logic", "Lógica del juego", "Lógica do jogo", "Логика игры"), &timing.simulation, IlionTheme::InfoBlue },
            { Lx("Sent to the GPU", "Envío a la GPU", "Envio à GPU", "Отправка на GPU"), &timing.renderSubmit, IlionTheme::InfoGold },
            { Lx("Presentation", "Presentación", "Apresentação", "Вывод"), &timing.present, IlionTheme::InfoLime },
        };
        const bool driver = timing.driver.has_value() || timing.gpuRender.has_value();
        if (driver)
        {
            parts.push_back({ "Driver", &timing.driver, IlionTheme::InfoCyan });
            parts.push_back({ Lx("Waiting", "Cola de espera", "Fila", "Очередь"), &timing.osRenderQueue, IlionTheme::InfoAmber });
            parts.push_back({ "GPU", &timing.gpuRender, IlionTheme::MultiplierTone(6) });
        }
        else
            parts.push_back({ Lx("Driver and GPU", "Driver y GPU", "Driver e GPU", "Драйвер и GPU"), nullptr, pal::Dim });
        const float each = (q.y - 10.f - top) / parts.size();
        for (size_t i = 0; i < parts.size(); i++)
        {
            const auto& part = parts[i];
            const bool there = part.entry != nullptr && part.entry->has_value();
            const float from = there ? std::clamp((float) (*part.entry)->position, 0.f, 1.f) : 0.f, to = there ? std::clamp(from + (float) (*part.entry)->length, 0.f, 1.f) : 0.f;
            BarRow(ImVec2(p.x + 24, top + 4 + each * i), ImVec2(q.x - 24, top + 4 + each * (i + 1)), part.name, from, to, part.colour,
                   there ? StrFmt("%.1f ms", (*part.entry)->length * whole).c_str() : Lx("not measured", "sin medir", "sem medir", "нет"), 210.f);
        }
    };

    static int upscalingTab = 0; // 0 the upscaler, 1 the resolution

    // The Doctor ------------------------------------------------------------------------------------------------------
    // misc/IlionDoctor.h judges the figures; here they are drawn. One switch turns off the two of them
    const bool doctorOn = config->MenuDoctor.value_or_default();
    // The tips of the drawn panels, in the letter of the pages
    const auto PanelTip = [&](const char* text)
    {
        PushContentStyle();
        ImGui::PushFont(fUi, U(18.f));
        WrappedTooltip("%s", text);
        ImGui::PopFont();
        PopContentStyle();
    };
    const auto LampTone = [&](IlionDoctor::Level level)
    { return level == IlionDoctor::Good ? IlionTheme::PilotOn : level == IlionDoctor::Fair ? pal::Yellow : level == IlionDoctor::Bad ? IlionTheme::PilotOff : pal::Dim; };
    const auto FigureTone = [&](IlionDoctor::Level level)
    { return level == IlionDoctor::Unknown ? pal::Text2 : level == IlionDoctor::Good ? pal::Text : level == IlionDoctor::Fair ? pal::Yellow : IlionTheme::PilotOff; };
    const auto LampAt = [&](float x, float y, const ImVec4& tone) { IlionTheme::Tiles::Lamp(dl, P(x, y), U(6.5f), tone); };

    // A small key with its lamp, against the right edge of the head of a panel; its left edge comes back in left
    const auto HeadKey = [&](const char* id, ImVec2 p, ImVec2 q, const ImVec4& lamp, const char* text, float& left)
    {
        const float width = Measure(fBold, 19.f, text).x + 50.f;
        left = q.x - 20.f - width;
        At(left, p.y + 13.f);
        const bool pressed = ImGui::InvisibleButton(id, Sz(width, 34.f));
        dl->AddRectFilled(P(left, p.y + 13.f), P(q.x - 20.f, p.y + 47.f), Col(ImGui::IsItemHovered() ? IlionTheme::Tiles::Mixed(pal::PanelHi, pal::Text, 0.14f) : pal::PanelHi), U(17.f));
        LampAt(left + 18.f, p.y + 30.f, lamp);
        Text(fBold, 19.f, ImVec2(left + 34.f, p.y + 20.f), pal::Text, text);
        return pressed;
    };
    // The arrow of the ways back: a turn to the left (the letters of the menu don't have one)
    const auto BackArrow = [&](float x, float y, float r, const ImVec4& tone)
    {
        dl->PathArcTo(P(x, y + r * 0.15f), U(r), -2.6f, 1.9f, 20);
        dl->PathStroke(Col(tone), 0, U(2.4f));
        const float tx = x - r * 0.86f, ty = y - r * 0.40f;
        dl->AddTriangleFilled(P(tx - r * 0.55f, ty - r * 0.65f), P(tx - r * 0.25f, ty + r * 0.75f), P(tx + r * 0.85f, ty + r * 0.05f), Col(tone));
    };
    const auto DoctorPanel = [&](ImVec2 p, ImVec2 q, const char* note)
    {
        const float top = InfoPanel(p, q, "Doctor");
        float left = 0.f;
        if (HeadKey("##DoctorSwitch", p, q, doctorOn ? IlionTheme::PilotOn : IlionTheme::PilotOff, IlionTheme::Tiles::offOn[doctorOn ? 1 : 0], left))
        {
            config->MenuDoctor = !doctorOn;
            config->SaveMenuPreferences();
        }
        if (ImGui::IsItemHovered())
            PanelTip(Lx("The Doctor watches while you play and tells you what to improve. Off, it measures nothing.",
                                    "El Doctor vigila mientras juegas y te dice qué mejorar. Apagado, no mide nada.",
                                    "O Doutor vigia enquanto você joga e diz o que melhorar. Desligado, não mede nada.",
                                    "Доктор следит за игрой и подсказывает, что улучшить. Выключен — ничего не измеряет."));
        if (doctorOn && note != nullptr)
            Text(fUi, 19.f, ImVec2(left - 14.f - Measure(fUi, 19.f, note).x, p.y + 20), pal::Text2, note);
        return top;
    };
    // The name of a row with its lamp
    const auto DoctorName = [&](ImVec2 p, float middle, float width, IlionDoctor::Level level, const char* name, bool known = true)
    {
        LampAt(p.x + 32.f, middle, LampTone(level));
        const float size = IlionTheme::Tiles::FitSize(fUi, U(21.f), U(14.f), U(width) / IlionTheme::letter, name) / U(1.f);
        Text(fUi, size, ImVec2(p.x + 50.f, middle - size * 0.5f), known ? pal::Text : pal::Text2, name);
    };
    // Red to green, the same for every figure: the needle at the right is well
    const auto Gauge = [&](float left, float right, float middle, float place, bool known)
    {
        const ImU32 bad = Col(IlionTheme::PilotOff, known ? 0.95f : 0.22f), fair = Col(pal::Yellow, known ? 0.95f : 0.22f), good = Col(IlionTheme::PilotOn, known ? 0.80f : 0.18f);
        const float x1_ = left + (right - left) / 3.f, x2_ = left + (right - left) * 2.f / 3.f, y0 = middle - 5.f, y1 = middle + 5.f, soft = (right - left) * 0.07f;
        dl->AddRectFilled(P(left, y0), P(x1_ - soft, y1), bad, U(5.f), ImDrawFlags_RoundCornersLeft);
        dl->AddRectFilledMultiColor(P(x1_ - soft, y0), P(x1_ + soft, y1), bad, fair, fair, bad);
        dl->AddRectFilled(P(x1_ + soft, y0), P(x2_ - soft, y1), fair);
        dl->AddRectFilledMultiColor(P(x2_ - soft, y0), P(x2_ + soft, y1), fair, good, good, fair);
        dl->AddRectFilled(P(x2_ + soft, y0), P(right, y1), good, U(5.f), ImDrawFlags_RoundCornersRight);
        if (!known)
            return;
        const float x = left + 4.f + (right - left - 8.f) * std::clamp(place, 0.f, 1.f);
        dl->AddRectFilled(P(x - 5.f, middle - 15.f), P(x + 5.f, middle + 15.f), Col(pal::Panel), U(4.f));
        dl->AddRectFilled(P(x - 2.5f, middle - 13.f), P(x + 2.5f, middle + 13.f), Col(pal::Text), U(2.f));
    };
    const auto DoctorFigure = [&](ImVec2 q, float middle, float room, IlionDoctor::Level level, const std::string& text)
    {
        const float size = IlionTheme::Tiles::FitSize(fBold, U(22.f), U(14.f), U(room) / IlionTheme::letter, text.c_str()) / U(1.f);
        Text(fBold, size, ImVec2(q.x - 26.f - Measure(fBold, size, text.c_str()).x, middle - size * 0.5f), FigureTone(level), text.c_str());
    };
    const char* const unmeasured = Lx("not measured", "sin medir", "sem medir", "нет");
    // One line of advice: what happens and, when ILION can do it, the key that does it
    const auto AdviceRow = [&](int row, ImVec2 p, ImVec2 q, float middle, IlionDoctor::Level level, const char* text, const char* key)
    {
        const float room = q.x - p.x - 76.f - (key != nullptr ? 146.f : 0.f);
        DoctorName(p, middle, room, level, text, level != IlionDoctor::Unknown);
        if (key == nullptr)
            return false;
        At(q.x - 150.f, middle - 20.f);
        ImGui::PushID(row);
        const bool pressed = Button("##advice", key, ImVec2(126.f, 40.f), false, pal::Green, 19.f);
        ImGui::PopID();
        return pressed;
    };
    const auto GoTo = [&](int where, int sub)
    {
        section = where;
        designAdvanced[where] = false;
        if (where == 1)
            upscalingTab = sub;
        else if (sub >= 0)
            subTab[where] = sub;
    };

    // Whether frame generation goes well
    const auto FgDoctorPanel = [&](ImVec2 p, ImVec2 q)
    {
        const auto f = gDoctor.Get();
        const bool watching = doctorOn && gDoctorOn;
        const float top = DoctorPanel(p, q, !watching || !f.any ? nullptr : f.live ? Lx("live", "en vivo", "ao vivo", "сейчас") : Lx("as you played", "según jugabas", "enquanto jogava", "по ходу игры"));
        if (!watching)
        {
            fitCentred(fUi, 22.f, 15.f, ImVec2(p.x + 24, (top + q.y) * 0.5f - 13), ImVec2(q.x - 24, (top + q.y) * 0.5f + 13), pal::Text2,
                       !doctorOn ? Lx("Doctor off: it measures nothing", "Doctor apagado: no mide nada", "Doutor desligado: não mede nada", "Доктор выключен: ничего не измеряет")
                                 : Lx("Waiting for the game", "Esperando al juego", "Esperando o jogo", "Ожидание игры"));
            return;
        }
        const float each = (q.y - 8.f - top) / 5.f, left = p.x + 218.f, right = q.x - 158.f;
        const auto row = [&](int n, const char* name, const IlionDoctor::Lamp& lamp, float place, const std::string& figure, const char* tip)
        {
            const float middle = top + 2.f + each * (n + 0.5f);
            const bool known = lamp.shown != IlionDoctor::Unknown;
            DoctorName(p, middle, left - p.x - 62.f, lamp.shown, name, known);
            if (n == 3 && known && f.asked > 1 && f.asked <= 8)
            {
                // As many pieces as frames asked for, lit the ones that come
                const float width = (right - left - 6.f * (f.asked - 1)) / f.asked;
                for (int i = 0; i < f.asked; i++)
                    dl->AddRectFilled(P(left + i * (width + 6.f), middle - 5.f), P(left + i * (width + 6.f) + width, middle + 5.f),
                                      Col(i < f.applied && !f.failed ? LampTone(lamp.shown) : pal::Field, i < f.applied && !f.failed ? 0.8f : 1.f), U(5.f));
            }
            else
                Gauge(left, right, middle, place, known);
            DoctorFigure(q, middle, 124.f, lamp.shown, known ? figure : n == 3 && !gDoctorGenerating ? std::string(IlionTheme::Tiles::offOn[0]) : std::string(unmeasured));
            At(p.x + 12.f, middle - each * 0.5f + 2.f);
            ImGui::PushID(n);
            ImGui::InvisibleButton("##doctorRow", Sz(q.x - p.x - 24.f, each - 4.f));
            ImGui::PopID();
            if (ImGui::IsItemHovered())
                PanelTip(tip);
        };
        row(0, Lx("Real FPS", "FPS reales", "FPS reais", "Реальные FPS"), gDoctor.real, IlionDoctor::kRealFps.Place(f.realFps), StrFmt("%.0f", f.realFps),
            Lx("The frames your game really draws. From 60 up, generating more goes well; under 45 the response suffers.",
               "Los fotogramas que dibuja de verdad tu juego. A partir de 60 generar más va bien; por debajo de 45 la respuesta se resiente.",
               "Os quadros que seu jogo desenha de verdade. A partir de 60 gerar mais vai bem; abaixo de 45 a resposta sofre.",
               "Кадры, которые игра рисует сама. От 60 генерация идёт хорошо; ниже 45 страдает отклик."));
        row(1, Lx("Latency", "Latencia", "Latência", "Задержка"), gDoctor.latency, IlionDoctor::kLatency.Place(f.latencyMs), StrFmt("%.1f ms", f.latencyMs),
            Lx("The time your action takes to be seen. Under 40 ms it feels immediate; over 60 ms it is noticed. The game has to send its marks (Reflex) to measure it.",
               "Lo que tarda en verse lo que haces. Por debajo de 40 ms se siente inmediato; por encima de 60 ms se nota. Para medirla el juego tiene que mandar sus marcas (Reflex).",
               "O tempo até ver o que você faz. Abaixo de 40 ms parece imediato; acima de 60 ms se nota. Para medir, o jogo precisa enviar suas marcas (Reflex).",
               "Время до появления вашего действия. До 40 мс — сразу; больше 60 мс — заметно. Для измерения игра должна отправлять метки (Reflex)."));
        row(2, Lx("Hitches", "Tirones", "Engasgos", "Рывки"), gDoctor.hitches, IlionDoctor::kHitches.Place(f.hitches), StrFmt("%d / min", f.hitches),
            Lx("Frames that took more than twice the usual, in the last minute of play. Loads don't count, nor does the menu. It needs 10 seconds of play.",
               "Fotogramas que tardaron más del doble de lo normal, en el último minuto de juego. No cuentan las cargas ni el menú. Necesita 10 segundos de juego.",
               "Quadros que levaram mais do dobro do normal, no último minuto de jogo. Carregamentos e menu não contam. Precisa de 10 segundos de jogo.",
               "Кадры вдвое дольше обычного за последнюю минуту игры. Загрузки и меню не считаются. Нужно 10 секунд игры."));
        row(3, Lx("Multiplier", "Multiplicador", "Multiplicador", "Множитель"), gDoctor.multiplier, 0.f,
            f.failed ? std::string(Lx("fails", "falla", "falha", "сбой")) : StrFmt(Lx("%s of %d", "%s de %d", "%s de %d", "%s из %d"),
                            f.times > 0.0 && std::abs(f.times - f.applied) > 0.1 ? std::format("{:.1f}", f.times).c_str() : std::to_string(f.applied).c_str(), f.asked),
            Lx("Whether the generator gives the frames you ask it for, counted on the way to the screen.", "Si el generador da los fotogramas que le pides, contados camino de la pantalla.",
               "Se o gerador entrega os quadros que você pede, contados a caminho da tela.", "Выдаёт ли генератор запрошенные кадры: считаются на пути к экрану."));
        row(4, Lx("Game's VRAM", "VRAM del juego", "VRAM do jogo", "VRAM игры"), gDoctor.vram, IlionDoctor::kVram.Place(f.vramShare), StrFmt("%.1f GB · %.0f%%", f.vramUsedGb, f.vramShare),
            Lx("The video memory this game uses, out of what Windows lets it have. Almost full, it gives hitches.", "La memoria de vídeo que usa este juego, sobre lo que Windows le deja. Casi llena, da tirones.",
               "A memória de vídeo que este jogo usa, sobre o que o Windows permite. Quase cheia, dá engasgos.", "Видеопамять игры из доступной ей в Windows. Почти полная — рывки."));
    };

    // What to do about it: five things that are always looked at, first the ones that go wrong
    const auto FgAdvicePanel = [&](ImVec2 p, ImVec2 q)
    {
        struct Advice
        {
            IlionDoctor::Level level = IlionDoctor::Unknown;
            std::string text;
            const char* key = nullptr;
            std::function<void()> act;
        };
        using IlionDoctor::Level;
        const auto f = gDoctor.Get();
        const bool watching = doctorOn && gDoctorOn && f.any, generating = watching && gDoctorGenerating;
        // An advice doesn't come and go: it changes when the new one has lasted three seconds
        const auto steady = [&](int which, int now_)
        {
            static struct { int shown = -1; double since = 0.0; } kept[2];
            auto& k = kept[which];
            if (now_ == k.shown || k.shown < 0 || now_ < 0)
                k.shown = now_, k.since = 0.0;
            else if (k.since <= 0.0)
                k.since = ctx.now;
            else if (ctx.now - k.since > 3000.0)
                k.shown = now_, k.since = 0.0;
            return k.shown;
        };
        // Frame generation takes from the real frames: the ones there are with it on, there are at least without it. From
        // 115, or what the screen shows, it adds little and costs latency
        const float enough = screenHz > 0 ? (std::min)(115.0f, ScreenCap()) : 115.0f;
        // Held under what the screen shows, generated frames take the place of real ones: a screen of 165 Hz with 2X has
        // room for 78 real ones. When that is less than there are, it is better without
        const float cap_ = ScreenCap(), limit_ = config->FramerateLimit.value_or_default();
        const bool fastScreen = screenHz >= 240, over = f.finalFps > screenHz && !(limit_ > 0.5f && limit_ <= (float) screenHz + 0.5f) && !config->ForceVsync.value_or(false);
        const bool costly = !fastScreen && cap_ > 0.0f && over && cap_ * 0.5f < f.realFps * 0.9f;
        // What it did without frame generation in these same conditions, measured
        static double alone = -1.0;
        static std::string aloneIn;
        const std::string here = CompareConditions(state);
        if (aloneIn != here)
            alone = -1.0, aloneIn = here;
        if (watching && !generating && f.realFps > 0.0)
            alone = limit_ > 0.5f && f.realFps > limit_ * 0.92f ? (std::max)(alone, f.realFps) : f.realFps;
        const bool better = !fastScreen && generating && alone >= 80.0 && f.realFps > 0.0 && alone > f.realFps * 1.25;
        const bool spare = steady(0, !generating || f.realFps < 0.0 ? -1 : f.realFps >= enough || costly || better ? 1 : 0) == 1;
        const bool externalFg = IlionDynamicMfg::Current() == IlionDynamicMfg::Provider::DlssgGame && state.activeFgOutput == FGOutput::NoFG;
        const bool canSwitch = externalFg ? StreamlineHooks::isDlssgHooked() : CanToggleFrameGeneration(state);
        const auto turnFg = [&state, config, externalFg](bool on)
        {
            return [&state, config, externalFg, on]()
            {
                if (!externalFg)
                {
                    if (config->IsFGEnabled() != on)
                        ToggleFrameGeneration(state, config);
                    return;
                }
                config->FGDLSSGOverrideInterpolationCount = on ? 1 : 0;
                StreamlineHooks::requestDlssgOptionsUpdate(on ? "FG 2X (Doctor)" : "FG off (Doctor)");
            };
        };
        const auto times = [&](int n) { return [=]() { IlionDynamicMfg::SetMaxCount(n - 1); }; };
        const bool dynamic = IlionDynamicMfg::BackendDynamic() || IlionDynamicMfg::DynamicEnabled();
        std::vector<Advice> all;

        // The multiplier for the real frames there are
        {
            Advice a;
            const Level real = watching ? gDoctor.real.shown : IlionDoctor::Unknown;
            static const char* const keys[] = { "", "", "2X", "3X", "4X", "5X", "6X", "7X", "8X" };
            const int lower = real == IlionDoctor::Bad ? 2 : std::clamp(f.asked - 1, 2, 8);
            a.level = real;
            // Off, and no more frames than the screen shows
            const auto offAndHeld = [&, cap_]()
            {
                turnFg(false)();
                if (cap_ > 0.0f && !fastScreen && !(limit_ > 0.5f && limit_ <= cap_ + 0.5f))
                {
                    _limitFps = cap_;
                    config->FramerateLimit = cap_;
                }
            };
            if (watching && !generating)
            {
                // Without frame generation: whether it would help
                const int now_ = steady(1, f.realFps < 0.0 ? -1 : f.realFps >= (std::min)(90.0f, enough) ? 2 : f.realFps >= 45.0 ? 1 : 0);
                a.level = now_ < 0 ? IlionDoctor::Unknown : now_ == 2 ? IlionDoctor::Good : now_ == 1 ? IlionDoctor::Fair : IlionDoctor::Bad;
                if (now_ < 0)
                    a.text = Lx("Real FPS: not measured", "FPS reales: sin medir", "FPS reais: sem medir", "Реальные FPS: нет данных");
                else if (const float limit = config->FramerateLimit.value_or_default(); limit > 0.5f && f.realFps > limit * 0.92f)
                    a.level = IlionDoctor::Good, a.text = Lx("You reach your FPS limit", "Llegas a tu límite de FPS", "Você chega ao seu limite de FPS", "Вы достигли лимита FPS");
                else if (now_ == 1 && cap_ > 0.0f && !fastScreen && cap_ * 0.5f < f.realFps * 0.9f)
                    a.level = IlionDoctor::Good, a.text = StrFmt(Lx("Fine for your %d Hz without Frame Gen", "Bien para tus %d Hz sin Frame Gen", "Bom para seus %d Hz sem Frame Gen", "Для %d Гц хватает без Frame Gen"), screenHz);
                else if (now_ == 2)
                    a.text = Lx("You are fine without Frame Gen", "Vas bien sin Frame Gen", "Vai bem sem Frame Gen", "Frame Gen не нужен");
                else if (now_ == 1)
                {
                    a.text = Lx("Frame Gen at 2X would help", "Te vendría bien Frame Gen en 2X", "Frame Gen em 2X ajudaria", "Поможет Frame Gen 2X");
                    if (canSwitch)
                        a.key = Lx("Turn on", "Activar", "Ligar", "Включить"), a.act = turnFg(true);
                }
                else
                {
                    a.text = Lx("Few FPS: first lower the game's quality", "Pocos FPS: baja antes la calidad del escalado", "Poucos FPS: antes reduza a qualidade", "Мало FPS: сначала снизьте качество");
                    a.key = Lx("See", "Ver", "Ver", "Открыть");
                    a.act = [&]() { GoTo(1, 0); };
                }
            }
            else if (watching && gDoctor.multiplier.shown == IlionDoctor::Bad)
                a.level = IlionDoctor::Bad, a.text = Lx("The generator fails: choose another", "El generador falla: elige otro", "O gerador falha: escolha outro", "Генератор не работает: выберите другой");
            else if (watching && gDoctor.multiplier.shown == IlionDoctor::Fair)
                a.level = (std::max)(real, IlionDoctor::Fair), a.text = Lx("It gives fewer frames than asked", "Da menos fotogramas de los pedidos", "Dá menos quadros do que o pedido", "Кадров меньше, чем запрошено");
            else if (spare)
            {
                // A very fast screen still shows what is generated
                a.level = fastScreen ? IlionDoctor::Good : IlionDoctor::Fair;
                a.text = fastScreen ? std::string(Lx("FPS to spare: Frame Gen is optional", "Te sobran FPS: Frame Gen es opcional", "FPS de sobra: Frame Gen é opcional", "FPS с запасом: Frame Gen по желанию"))
                         : better && cap_ > 0.0f ? StrFmt(Lx("Without FG you had %.0f real: off, limit %.0f", "Sin FG tenías %.0f reales: apágalo, límite %.0f", "Sem FG tinha %.0f reais: desligue, limite %.0f", "Без FG было %.0f: выключите, лимит %.0f"), alone, cap_)
                         : better   ? StrFmt(Lx("Without Frame Gen you had %.0f real FPS", "Sin Frame Gen tenías %.0f FPS reales", "Sem Frame Gen você tinha %.0f FPS reais", "Без Frame Gen было %.0f FPS"), alone)
                         : cap_ > 0.0f ? StrFmt(Lx("Better without Frame Gen, limit %.0f", "Te conviene sin Frame Gen, límite %.0f", "Melhor sem Frame Gen, limite %.0f", "Лучше без Frame Gen, лимит %.0f"), cap_)
                                    : std::string(Lx("You don't need Frame Gen: better real FPS", "No necesitas Frame Gen: mejor FPS reales", "Não precisa de Frame Gen: melhor FPS reais", "Frame Gen не нужен: лучше реальные FPS"));
                static std::string offKey;
                offKey = !fastScreen && cap_ > 0.0f ? Lx("Apply", "Aplicar", "Aplicar", "Применить") : Lx("Turn off", "Apagar", "Desligar", "Выключить");
                if (canSwitch)
                    a.key = offKey.c_str(), a.act = offAndHeld;
            }
            else if (real == IlionDoctor::Unknown)
                a.text = Lx("Real FPS: not measured", "FPS reales: sin medir", "FPS reais: sem medir", "Реальные FPS: нет данных");
            else if (real == IlionDoctor::Good)
                a.text = Lx("Enough real FPS for this multiplier", "FPS reales de sobra para este multiplicador", "FPS reais suficientes para este multiplicador", "Реальных FPS хватает");
            else if (f.asked > 2 && !dynamic)
            {
                a.text = Lx("Few real FPS: lower the multiplier", "Pocos FPS reales: baja el multiplicador", "Poucos FPS reais: reduza o multiplicador", "Мало реальных FPS: снизьте множитель");
                a.key = keys[lower];
                a.act = times(lower);
            }
            else if (const float limit = config->FramerateLimit.value_or_default(); limit > 0.5f && f.finalFps > limit * 0.92f)
                a.text = Lx("Your FPS limit leaves few real ones", "Tu límite de FPS deja pocos reales", "Seu limite de FPS deixa poucos reais", "Лимит оставляет мало реальных FPS");
            else
            {
                a.text = Lx("Few real FPS: lower the game's quality", "Pocos FPS reales: baja la calidad del escalado", "Poucos FPS reais: reduza a qualidade", "Мало реальных FPS: снизьте качество");
                a.key = Lx("See", "Ver", "Ver", "Открыть");
                a.act = [&]() { GoTo(1, 0); };
            }
            all.push_back(a);
        }
        // Low latency, and what it gives
        {
            Advice a;
            const bool reducing = InputCommon::low_latency_on() && InputCommon::active_output() != LowLatencyMode::None;
            const char* reducer = IlionLatency::TechName(InputCommon::active_output());
            const Level measured = watching ? gDoctor.latency.shown : IlionDoctor::Unknown;
            if (!reducing && IlionLatency::Current() != IlionLatency::Auto)
            {
                a.level = IlionDoctor::Bad;
                a.text = Lx("Low latency is off", "La baja latencia está apagada", "A baixa latência está desligada", "Низкая задержка выключена");
                a.key = Lx("Turn on", "Activar", "Ligar", "Включить");
                a.act = []() { IlionLatency::Apply(IlionLatency::Auto); };
            }
            else if (!reducing)
                a.level = IlionDoctor::Fair, a.text = Lx("Turn on Reflex in the game", "Activa Reflex en el juego", "Ative o Reflex no jogo", "Включите Reflex в игре");
            else if (measured == IlionDoctor::Bad && f.asked > 2 && !dynamic)
            {
                a.level = measured;
                a.text = Lx("High latency: lower the multiplier", "Latencia alta: baja el multiplicador", "Latência alta: reduza o multiplicador", "Большая задержка: снизьте множитель");
                a.key = "2X";
                a.act = times(2);
            }
            else if (measured == IlionDoctor::Bad)
            {
                a.level = measured;
                a.text = Lx("High latency: lower the game's quality", "Latencia alta: baja la calidad del escalado", "Latência alta: reduza a qualidade", "Большая задержка: снизьте качество");
                a.key = Lx("See", "Ver", "Ver", "Открыть");
                a.act = [&]() { GoTo(1, 0); };
            }
            else
                a.level = IlionDoctor::Good, a.text = StrFmt(Lx("Low latency on: %s", "Baja latencia activa: %s", "Baixa latência ativa: %s", "Низкая задержка: %s"), reducer);
            all.push_back(a);
        }
        // More frames than the screen shows
        {
            Advice a;
            const float cap = ScreenCap();
            const bool held = config->ForceVsync.value_or(false) || (config->FramerateLimit.value_or_default() > 0.5f && config->FramerateLimit.value_or_default() <= (float) screenHz + 0.5f);
            if (cap <= 0.0f || (!held && (!watching || f.finalFps <= 0.0)))
                a.text = Lx("Your screen: not measured", "Tu pantalla: sin medir", "Sua tela: sem medir", "Ваш экран: нет данных");
            else if (held || f.finalFps <= screenHz)
                a.level = IlionDoctor::Good, a.text = StrFmt(Lx("Within your %d Hz", "Dentro de tus %d Hz", "Dentro dos seus %d Hz", "В пределах %d Гц"), screenHz);
            else if (spare && screenHz < 240)
                a.text = StrFmt(Lx("With Frame Gen you go over your %d Hz", "Con Frame Gen pasas de tus %d Hz", "Com Frame Gen passa dos seus %d Hz", "С Frame Gen больше %d Гц"), screenHz);
            else if (const int fits = (std::clamp)((int) (cap / (std::max)(60.0f, (float) f.realFps * 0.9f)), 2, 8); f.asked > fits && !dynamic)
            {
                // Limited with this multiplier too few of them would be real: fewer generated first
                static const char* const keys[] = { "", "", "2X", "3X", "4X", "5X", "6X", "7X", "8X" };
                a.level = IlionDoctor::Fair;
                a.text = StrFmt(Lx("Over your %d Hz: lower the multiplier", "Pasas de tus %d Hz: baja el multiplicador", "Passa dos seus %d Hz: reduza o multiplicador", "Больше %d Гц: снизьте множитель"), screenHz);
                a.key = keys[(std::min)(fits, 8)];
                a.act = times((std::min)(fits, 8));
            }
            else if (f.asked > 1 && (cap / f.asked < 45.0f || cap / f.asked < f.realFps * 0.9f))
                a.level = IlionDoctor::Good, a.text = StrFmt(Lx("Over your %d Hz: it takes nothing from you", "Pasas de tus %d Hz: no te quita nada", "Passa dos seus %d Hz: não tira nada", "Больше %d Гц: это не мешает"), screenHz);
            else
            {
                a.level = IlionDoctor::Fair;
                a.text = StrFmt(Lx("Over your %d Hz: limit the FPS", "Pasas de tus %d Hz: limita los FPS", "Passa dos seus %d Hz: limite os FPS", "Больше %d Гц: ограничьте FPS"), screenHz);
                static std::string capKey;
                capKey = StrFmt("%.0f FPS", cap);
                a.key = capKey.c_str();
                a.act = [&, cap]()
                {
                    _limitFps = cap;
                    config->FramerateLimit = cap;
                };
            }
            all.push_back(a);
        }
        // Another generator on top of this one. AMD's driver is asked in the background, once
        {
            Advice a;
            static bool motion = false;
            static ULONGLONG looked = 0;
            Afmf().Start();
            if (GetTickCount64() - looked > 1000)
            {
                looked = GetTickCount64();
                motion = ExternalFgEngine().IsRunning();
                Afmf().ReadLive();
            }
            const auto amd = Afmf().Get();
            const bool afmf = amd.live >= 0 ? amd.live == 1 : amd.phase == 2 && amd.enabled;
            if ((generating ? 1 : 0) + (afmf ? 1 : 0) + (motion ? 1 : 0) > 1)
            {
                a.level = IlionDoctor::Bad;
                a.text = StrFmt(Lx("%s is on too: leave only one", "%s también está encendido: deja uno", "%s também está ligado: deixe um", "%s тоже включён: оставьте один"), afmf ? "AFMF" : "Super Motion");
                a.key = Lx("See", "Ver", "Ver", "Открыть");
                a.act = [&]()
                {
                    for (int i = 0; i < (int) std::size(subs); i++)
                        if (strcmp(subs[i].name[0], "External FG") == 0)
                            GoTo(2, i);
                };
            }
            else if (amd.phase == 1)
                a.text = Lx("Asking AMD's driver...", "Preguntando al driver de AMD...", "Perguntando ao driver da AMD...", "Запрос к драйверу AMD...");
            else if (!generating && !afmf && !motion)
                a.level = IlionDoctor::Good, a.text = Lx("No generator on", "Ningún generador encendido", "Nenhum gerador ligado", "Генераторы выключены");
            else
                a.level = IlionDoctor::Good, a.text = Lx("Only one generator on", "Un solo generador encendido", "Só um gerador ligado", "Включён один генератор");
            all.push_back(a);
        }
        // Hitches, and the memory that often gives them
        {
            Advice a;
            const Level memory = watching ? gDoctor.vram.shown : IlionDoctor::Unknown, hitches = watching ? gDoctor.hitches.shown : IlionDoctor::Unknown;
            if (memory > IlionDoctor::Good)
                a.level = memory, a.text = Lx("VRAM almost full: lower the game's textures", "VRAM casi llena: baja las texturas del juego", "VRAM quase cheia: reduza as texturas do jogo", "VRAM почти полна: снизьте текстуры");
            else if (hitches > IlionDoctor::Good)
                a.level = hitches, a.text = Lx("Hitches with free VRAM: lower the game's settings", "Tirones con VRAM libre: baja ajustes del juego", "Engasgos com VRAM livre: reduza ajustes do jogo", "Рывки: снизьте настройки игры");
            else if (memory == IlionDoctor::Unknown && hitches == IlionDoctor::Unknown)
                a.text = Lx("Smoothness: not measured", "Suavidad: sin medir", "Suavidade: sem medir", "Плавность: нет данных");
            else if (hitches == IlionDoctor::Unknown)
                a.level = IlionDoctor::Good, a.text = Lx("Free VRAM; hitches are counted as you play", "VRAM libre; los tirones se cuentan al jugar", "VRAM livre; engasgos contam ao jogar", "VRAM свободна; рывки считаются в игре");
            else
                a.level = IlionDoctor::Good, a.text = Lx("No hitches and free VRAM", "Sin tirones y con VRAM libre", "Sem engasgos e com VRAM livre", "Без рывков, VRAM свободна");
            all.push_back(a);
        }

        std::stable_sort(all.begin(), all.end(), [](const Advice& a, const Advice& b) { return a.level > b.level; });
        const int wrong = (int) std::count_if(all.begin(), all.end(), [](const Advice& a) { return a.level > IlionDoctor::Good; });
        const std::string note = wrong == 0 ? std::string(watching ? Lx("all in order", "todo en orden", "tudo em ordem", "всё в порядке") : "")
                                 : wrong == 1 ? std::string(Lx("1 thing to improve", "1 cosa por mejorar", "1 coisa a melhorar", "1 совет"))
                                              : StrFmt(Lx("%d things to improve", "%d cosas por mejorar", "%d coisas a melhorar", "советов: %d"), wrong);
        // The way back of the last advice taken, while what it changed stays as it left it
        static std::vector<IlionChanges::Change> taken;
        for (const auto& change : taken)
            if (change.which >= IlionChanges::last.size() || IlionChanges::last[change.which].text != change.to)
            {
                taken.clear();
                break;
            }
        const float top = InfoPanel(p, q, Lx("What I recommend", "Qué te recomiendo", "O que recomendo", "Рекомендации"), taken.empty() && !note.empty() ? note.c_str() : nullptr);
        if (!taken.empty())
        {
            float left = 0.f;
            const char* undo = Lx("Undo", "Deshacer", "Desfazer", "Отменить");
            const bool pressed = HeadKey("##undoAdvice", p, q, pal::PanelHi, undo, left);
            std::string what;
            for (const auto& change : taken)
                what += (what.empty() ? "" : "\n") + change.name + ": " + change.to + "  >  " + change.from;
            if (ImGui::IsItemHovered())
                PanelTip(what.c_str());
            BackArrow(left + 18.f, p.y + 30.f, 7.f, pal::Green);
            if (pressed)
            {
                for (const auto& change : taken)
                    change.undo();
                taken.clear();
                IlionChanges::Look(_limitFps, _mipBias, currentBackend, true);
            }
        }
        const float each = (q.y - 8.f - top) / all.size();
        for (size_t i = 0; i < all.size(); i++)
            if (AdviceRow((int) i, p, q, top + 2.f + each * (i + 0.5f), all[i].level, all[i].text.c_str(), all[i].key))
            {
                const auto before = IlionChanges::Now(_limitFps, _mipBias, currentBackend);
                all[i].act();
                IlionChanges::Look(_limitFps, _mipBias, currentBackend, true);
                taken.clear();
                for (size_t n = 0; n < before.size() && n < IlionChanges::last.size(); n++)
                    if (before[n].text != IlionChanges::last[n].text)
                        taken.push_back({ n, before[n].name, before[n].text, IlionChanges::last[n].text, before[n].restore });
            }
    };

    // Whether the upscaler goes well, from what is measured already
    const auto UpscalerDoctorPanel = [&](ImVec2 p, ImVec2 q)
    {
        using IlionDoctor::Level;
        const float top = DoctorPanel(p, q, doctorOn ? Lx("live", "en vivo", "ao vivo", "сейчас") : nullptr);
        if (!doctorOn)
        {
            fitCentred(fUi, 22.f, 15.f, ImVec2(p.x + 24, (top + q.y) * 0.5f - 13), ImVec2(q.x - 24, (top + q.y) * 0.5f + 13), pal::Text2,
                       Lx("Doctor off: it measures nothing", "Doctor apagado: no mide nada", "Doutor desligado: não mede nada", "Доктор выключен: ничего не измеряет"));
            return;
        }
        const bool own = IsUpscalerActive(feature) && feature->RenderWidth() > 0, works = own || rayUpscales;
        const unsigned inW = own ? feature->RenderWidth() : rayUpscales ? rayNow.telemetry.renderW : 0, inH = own ? feature->RenderHeight() : rayUpscales ? rayNow.telemetry.renderH : 0;
        const unsigned outW = own ? feature->DisplayWidth() : rayUpscales ? rayNow.telemetry.outputW : 0;
        double cost = -1.0;
        if (own && state.UpscalerTimed())
        {
            double sum = 0.0;
            int n = 0;
            std::lock_guard lock(state.frameTimeMutex);
            const auto& times = state.upscaleTimes;
            for (size_t k = times.size() > 60 ? times.size() - 60 : 0; k < times.size(); k++)
                if (times[k] > 0.0)
                    sum += times[k], n++;
            cost = n > 0 ? sum / n : -1.0;
        }
        else if (rayUpscales && rayNow.telemetry.haveStats)
            cost = rayNow.telemetry.rawLast;
        static IlionDoctor::Lamp costLamp;
        static double fed = 0.0;
        if (ctx.now - fed > 1000.0)
        {
            fed = ctx.now;
            costLamp.Feed(cost >= 0.0 ? IlionDoctor::kUpscaler.Of(cost) : IlionDoctor::Unknown);
        }
        const float picture = inH > 0 ? IlionDoctor::PicturePlace(inH, (double) outW / (double) inW) : 0.f;
        const Level pictureLevel = inH > 0 ? IlionDoctor::LevelAt(picture) : IlionDoctor::Unknown;

        const float each = (q.y - 8.f - top) / 4.f, left = p.x + 278.f, right = q.x - 158.f;
        const auto middleOf = [&](int n) { return top + 2.f + each * (n + 0.5f); };
        // Who upscales
        {
            std::string name = rayUpscales ? std::string("Ray Reconstruction") : own ? UpscalerLabel(feature) : std::string(IlionTheme::Tiles::offOn[0]);
            if (const size_t cut = (std::min)(name.find(" \xC2\xB7"), name.find(" (")); cut != std::string::npos)
                name.resize(cut);
            DoctorName(p, middleOf(0), left - p.x - 62.f, works ? IlionDoctor::Good : IlionDoctor::Bad, Lx("In use", "En uso", "Em uso", "Используется"));
            DoctorFigure(q, middleOf(0), 300.f, works ? IlionDoctor::Good : IlionDoctor::Bad, name);
        }
        const bool timed = costLamp.shown != IlionDoctor::Unknown && cost >= 0.0;
        DoctorName(p, middleOf(1), left - p.x - 62.f, timed ? costLamp.shown : IlionDoctor::Unknown, Lx("Time per frame", "Tiempo por fotograma", "Tempo por quadro", "Время на кадр"), timed);
        Gauge(left, right, middleOf(1), IlionDoctor::kUpscaler.Place(cost), timed);
        DoctorFigure(q, middleOf(1), 124.f, timed ? costLamp.shown : IlionDoctor::Unknown, timed ? StrFmt("%.2f ms", cost) : std::string(unmeasured));
        DoctorName(p, middleOf(2), left - p.x - 62.f, pictureLevel, Lx("Internal resolution", "Resolución interna", "Resolução interna", "Внутр. разрешение"), inH > 0);
        Gauge(left, right, middleOf(2), picture, inH > 0);
        DoctorFigure(q, middleOf(2), 124.f, pictureLevel, inH > 0 ? StrFmt("%ux%u", inW, inH) : std::string("-"));

        // The most important thing to do, only one
        dl->AddLine(P(p.x + 24, middleOf(3) - each * 0.5f), P(q.x - 24, middleOf(3) - each * 0.5f), Col(pal::Line), 1.f);
        const bool ilionDecides = config->UpscaleRatioOverrideEnabled.value_or_default() || config->QualityRatioOverrideEnabled.value_or_default();
        if (!works)
            AdviceRow(0, p, q, middleOf(3), IlionDoctor::Bad, Lx("Turn on upscaling in the game", "Activa el escalado en el juego", "Ative o upscaling no jogo", "Включите масштабирование в игре"), nullptr);
        else if (pictureLevel > IlionDoctor::Good)
        {
            if (AdviceRow(0, p, q, middleOf(3), pictureLevel,
                          ilionDecides ? Lx("Low internal resolution: choose more quality", "Resolución interna baja: elige más calidad", "Resolução interna baixa: escolha mais qualidade", "Низкое разрешение: выберите качество выше")
                                       : Lx("Low internal resolution: raise the quality", "Resolución interna baja: sube la calidad", "Resolução interna baixa: aumente a qualidade", "Низкое разрешение: повысьте качество"),
                          ilionDecides ? Lx("See", "Ver", "Ver", "Открыть") : nullptr))
                GoTo(1, 1);
        }
        else if (timed && costLamp.shown > IlionDoctor::Good && rayUpscales)
            AdviceRow(0, p, q, middleOf(3), IlionDoctor::Good, Lx("Ray Reconstruction takes longer: it is normal", "Ray Reconstruction tarda más: es normal", "Ray Reconstruction demora mais: é normal", "Ray Reconstruction дольше: это нормально"), nullptr);
        else if (timed && costLamp.shown > IlionDoctor::Good)
            AdviceRow(0, p, q, middleOf(3), costLamp.shown, Lx("It takes long: try another model or version", "Tarda bastante: prueba otro modelo o versión", "Demora bastante: tente outro modelo ou versão", "Долго: попробуйте другую модель"), nullptr);
        else
            AdviceRow(0, p, q, middleOf(3), IlionDoctor::Good, Lx("All in order", "Todo en orden", "Tudo em ordem", "Всё в порядке"), nullptr);
    };

    // Who decides the resolution the game renders, and what it gives. The key says it and takes to where it is changed
    static std::optional<float> beforeRatio; // ILION's factor before the one asked for; empty: the game decided
    const auto QualityPanel = [&](ImVec2 p, ImVec2 q)
    {
        const bool own = IsUpscalerActive(feature) && feature->RenderWidth() > 0;
        const unsigned outW = own ? feature->DisplayWidth() : rayUpscales ? rayNow.telemetry.outputW : state.currentSwapchainDesc.BufferDesc.Width;
        const unsigned outH = own ? feature->DisplayHeight() : rayUpscales ? rayNow.telemetry.outputH : state.currentSwapchainDesc.BufferDesc.Height;
        const unsigned inW = own ? feature->RenderWidth() : rayUpscales ? rayNow.telemetry.renderW : 0, inH = own ? feature->RenderHeight() : rayUpscales ? rayNow.telemetry.renderH : 0;
        const float seen = inW > 0 ? (float) outW / (float) inW : 0.0f;
        const bool all = config->UpscaleRatioOverrideEnabled.value_or_default(), byMode = !all && config->QualityRatioOverrideEnabled.value_or_default();
        const float fixed = (std::max)(0.1f, config->UpscaleRatioOverrideValue.value_or_default());
        const float usual[] = { 1.0f, 1.3f, 1.5f, 1.7f, 2.0f, 3.0f };
        // ILION's factor is one of the qualities of the list: chosen here
        int chosen = -1;
        for (int i = 0; all && i < 6; i++)
            if (std::fabs(fixed - usual[i]) < 0.005f)
                chosen = i;

        const float top = InfoPanel(p, q, Lx("Resolution of the game", "Resolución del juego", "Resolução do jogo", "Разрешение игры"));
        const std::string who = all ? StrFmt("ILION %.2fx", fixed) : byMode ? std::string(Lx("ILION by mode", "ILION por modo", "ILION por modo", "ILION по режиму")) : std::string(Lx("Game", "Juego", "Jogo", "Игра"));
        float left = 0.f;
        if (HeadKey("##WhoDecides", p, q, all || byMode ? pal::Yellow : IlionTheme::PilotOn, who.c_str(), left))
            upscalingTab = 1;
        if (ImGui::IsItemHovered())
            PanelTip(all || byMode ? Lx("ILION decides the resolution, not the game's quality setting. Press to change it.", "La resolución la decide ILION, no la calidad del juego. Pulsa para cambiarlo.",
                                                     "Quem decide a resolução é o ILION, não a qualidade do jogo. Pressione para mudar.", "Разрешение выбирает ILION, а не качество игры. Нажмите, чтобы изменить.")
                                               : Lx("The quality chosen in the game decides the resolution. Press to let ILION do it.", "La resolución la decide la calidad que elijas en el juego. Pulsa si quieres que la decida ILION.",
                                                     "A resolução depende da qualidade escolhida no jogo. Pressione para o ILION decidir.", "Разрешение зависит от качества в игре. Нажмите, чтобы решал ILION."));
        const char* decides = Lx("decided by", "la decide", "decide", "решает");
        Text(fUi, 19.f, ImVec2(left - 12.f - Measure(fUi, 19.f, decides).x, p.y + 20), pal::Text2, decides);
        if (outW == 0 || outH == 0)
            return;

        if (all && chosen < 0)
        {
            // One factor for every quality: one figure, not six equal ones
            const bool applied = seen > 0.0f && std::fabs(seen - fixed) <= fixed * 0.03f;
            const unsigned w = applied ? inW : (unsigned) (outW / fixed), h = applied ? inH : (unsigned) (outH / fixed);
            const float share = (std::min)(1.0f, 1.0f / (fixed * fixed)), room = q.y - top, line = top + room * 0.20f;
            const std::string from = StrFmt("%ux%u", w, h), to = StrFmt("%ux%u", outW, outH);
            const char* arrow = "   >   ";
            float size = 38.f;
            while (size > 18.f && Measure(fBold, size, (from + arrow + to).c_str()).x > q.x - p.x - 52.f)
                size -= 1.f;
            float x = (p.x + q.x - Measure(fBold, size, (from + arrow + to).c_str()).x) * 0.5f;
            for (const auto& [text, tone] : { std::pair { from, IlionTheme::InfoAmber }, { std::string(arrow), pal::Text2 }, { to, IlionTheme::InfoCyan } })
            {
                Text(fBold, size, ImVec2(x, line - size * 0.5f), tone, text.c_str());
                x += Measure(fBold, size, text.c_str()).x;
            }
            const float bar = top + room * 0.43f;
            dl->AddRectFilled(P(p.x + 26, bar - 11), P(q.x - 26, bar + 11), Col(pal::Field), U(11.f));
            dl->AddRectFilled(P(p.x + 26, bar - 11), P(p.x + 26 + (std::max)(22.f, (q.x - p.x - 52.f) * share), bar + 11), Col(IlionTheme::InfoAmber), U(11.f));
            fitCentred(fUi, 21.f, 14.f, ImVec2(p.x + 24, top + room * 0.56f - 13), ImVec2(q.x - 24, top + room * 0.56f + 13), !applied && inW > 0 ? pal::Yellow : pal::Text,
                       !applied && inW > 0 ? Lx("It is applied when you change the quality in the game", "Se aplica al cambiar la calidad en el juego", "Aplica-se ao mudar a qualidade no jogo", "Применится при смене качества в игре")
                                           : StrFmt(Lx("The game draws %.0f%% of the pixels, whatever its quality", "El juego dibuja el %.0f %% de los píxeles, elijas la calidad que elijas",
                                                       "O jogo desenha %.0f%% dos pixels, seja qual for a qualidade", "Игра рисует %.0f%% пикселей при любом качестве"), share * 100.0f).c_str());
            At(p.x + 26.f, top + room * 0.72f);
            if (Button("##BackToGame", Lx("Remove ILION's resolution", "Quitar la resolución de ILION", "Tirar a resolução do ILION", "Убрать разрешение ILION"), ImVec2(q.x - p.x - 52.f, (std::min)(54.f, room * 0.2f)), false, pal::Green, 21.f))
                config->UpscaleRatioOverrideEnabled = false;
            return;
        }

        const char* names[] = { Lx("Native", "Nativo", "Nativo", "Нативное"), TrL("Ultra Quality"), TrL("Quality"), TrL("Balanced"), TrL("Performance"), TrL("Ultra Performance") };
        const CustomOptional<float>* asked[] = { &config->QualityRatio_DLAA, &config->QualityRatio_UltraQuality, &config->QualityRatio_Quality,
                                                 &config->QualityRatio_Balanced, &config->QualityRatio_Performance, &config->QualityRatio_UltraPerformance };
        float ratio[6];
        int active = -1;
        for (int i = 0; i < 6; i++)
        {
            ratio[i] = (std::max)(0.1f, byMode ? asked[i]->value_or_default() : usual[i]);
            if (seen > 0.0f && std::fabs(seen - ratio[i]) <= ratio[i] * 0.03f && (active < 0 || std::fabs(seen - ratio[i]) < std::fabs(seen - ratio[active])))
                active = i;
        }
        // A resolution of none of them (a dynamic one, or a game with its own): its own row
        const int rows = active < 0 && seen > 0.0f ? 7 : 6;
        const float foot_ = chosen >= 0 ? 54.f : 0.f, each = (q.y - 8.f - foot_ - top) / rows;
        for (int i = 0; i < rows; i++)
        {
            const bool own_ = i == 6, on = own_ || i == active;
            const float y0 = top + 2.f + each * i, y1 = y0 + each, middle = (y0 + y1) * 0.5f, factor = own_ ? seen : ratio[i];
            // Asked for with this list, not rendered by the game yet
            const bool waits = !own_ && i == chosen && i != active;
            bool over = false;
            if (!own_ && !byMode)
            {
                At(p.x + 12.f, y0 + 1.f);
                ImGui::PushID(i);
                if (ImGui::InvisibleButton("##quality", Sz(q.x - p.x - 24.f, each - 2.f)) && i != chosen)
                {
                    if (chosen < 0 || active == chosen)
                        beforeRatio = all ? std::optional<float>(fixed) : std::nullopt;
                    config->UpscaleRatioOverrideValue = usual[i];
                    config->UpscaleRatioOverrideEnabled = true;
                }
                over = ImGui::IsItemHovered();
                if (over)
                    PanelTip(Lx("Press to ask the game for this resolution. Some games change it at once; others wait until you touch their own quality setting.",
                                "Pulsa para pedirle esta resolución al juego. Unos la cambian al momento; otros esperan a que toques su propia opción de calidad.",
                                "Pressione para pedir esta resolução ao jogo. Alguns mudam na hora; outros esperam que você mexa na qualidade deles.",
                                "Нажмите, чтобы запросить это разрешение. Одни игры меняют сразу, другие — после смены качества в самой игре."));
                ImGui::PopID();
            }
            const ImVec4 lit = waits ? pal::Yellow : IlionTheme::InfoAmber;
            if (on || waits || over)
                dl->AddRectFilled(P(p.x + 12, y0 + 2), P(q.x - 12, y1 - 2), Col(pal::PanelHi, on || waits ? 1.f : 0.6f), U(9.f));
            const char* label = own_ ? Lx("Now", "Ahora", "Agora", "Сейчас") : names[i];
            const std::string name(label, ImGui::FindRenderedTextEnd(label));
            const float part = (std::min)(1.0f, 1.0f / (factor * factor)), from = p.x + 222.f, right = q.x - 208.f;
            const float size = IlionTheme::Tiles::FitSize(fUi, U(21.f), U(14.f), U(190.f) / IlionTheme::letter, name.c_str()) / U(1.f);
            Text(fUi, size, ImVec2(p.x + 26, middle - size * 0.5f), on || waits ? lit : pal::Text2, name.c_str());
            dl->AddRectFilled(P(from, middle - 7), P(right, middle + 7), Col(pal::Field), U(7.f));
            dl->AddRectFilled(P(from, middle - 7), P(from + (std::max)(14.f, (right - from) * part), middle + 7), Col(on || waits ? lit : pal::Dim), U(7.f));
            const std::string pixels = on ? StrFmt("%ux%u", inW, inH) : StrFmt("%ux%u", (unsigned) (outW / factor), (unsigned) (outH / factor)), share = StrFmt("%.0f%%", part * 100.0f);
            Text(fBold, 21.f, ImVec2(right + 16, middle - 11), on || waits ? lit : pal::Text2, pixels.c_str());
            Text(on ? fBold : fUi, 19.f, ImVec2(q.x - 26 - Measure(on ? fBold : fUi, 19.f, share.c_str()).x, middle - 10), on || waits ? lit : pal::Text2, share.c_str());
        }
        if (chosen < 0)
            return;
        // Whether the game took it, and the way back
        const float y = q.y - 58.f, middle = y + 25.f;
        const bool taken = active == chosen;
        dl->AddLine(P(p.x + 24, y - 2.f), P(q.x - 24, y - 2.f), Col(pal::Line), 1.f);
        const char* back = taken ? Lx("Remove", "Quitar", "Tirar", "Убрать") : Lx("Cancel", "Cancelar", "Cancelar", "Отмена");
        const float wide = Measure(fBold, 19.f, back).x + 32.f;
        DoctorName(p, middle, q.x - p.x - wide - 88.f, taken ? IlionDoctor::Good : IlionDoctor::Fair,
                   taken        ? Lx("Applied by the game", "Aplicada por el juego", "Aplicada pelo jogo", "Игра применила")
                   : seen > 0.f ? Lx("One step left: change the quality in the game", "Falta un paso: cambia la calidad en el juego", "Falta um passo: mude a qualidade no jogo", "Остался шаг: смените качество в игре")
                                : Lx("When the game upscales", "Cuando el juego escale", "Quando o jogo escalar", "Когда игра масштабирует"));
        At(q.x - 24.f - wide, middle - 19.f);
        // Cancelled: what there was before asking. Removed: the game's own quality
        if (Button("##BackToGame", back, ImVec2(wide, 38.f), false, pal::Green, 19.f))
        {
            config->UpscaleRatioOverrideEnabled = !taken && beforeRatio.has_value();
            if (!taken && beforeRatio.has_value())
                config->UpscaleRatioOverrideValue = beforeRatio.value();
        }
        if (ImGui::IsItemHovered())
            PanelTip(taken ? Lx("The game goes back to its own resolution when you change its quality.", "El juego vuelve a su propia resolución cuando cambies su calidad.",
                                "O jogo volta à própria resolução quando você mudar a qualidade.", "Игра вернёт своё разрешение, когда вы смените качество.")
                           : Lx("Forget this resolution: nothing changes in the game.", "Olvida esta resolución: en el juego no cambia nada.",
                                "Esquece esta resolução: nada muda no jogo.", "Забыть это разрешение: в игре ничего не изменится."));
    };

    // Home: a column for each technology -----------------------------------------------------------------------------
    const auto HomeTiles = [&]()
    {
        const auto catalog = GatherUpscalers(feature);
        if (upFamily < 0 || upFamily >= FamCount || !OfferedFamily(catalog, upFamily))
            upFamily = catalog.current >= 0 ? catalog.current : FamFsr4;
        auto& group = IlionTheme::Tiles::page.group;
        group = Lx("UPSCALING", "ESCALADO", "ESCALA", "МАСШТАБ");
        FamilyBlock(catalog);
        VariantBlock(catalog);
        ModelBlock();
        group = "FRAME GEN";
        FgSourceBlocks({ "FG Input", "FG Output", "FG Nvngx" });
        fgTileKey = !framed; // the framed styles have their own switch there
        FgPart(2);
        fgTileKey = false;
        group = Lx("LATENCY", "LATENCIA", "LATÊNCIA", "ЗАДЕРЖКА");
        LatencyTechBlocks({ "##llOutput" });
        LatencyModeBlock();
        LimitBlock();
        group.clear();
    };

    // Home's last row: what is turned on and off the most
    enum { swOverlay, swColour, swNeural, swRay };
    const auto HomeSwitch = [&](int which)
    {
        const auto one = [&](const char* key, const char* name, const auto& draw)
        {
            const int before = IlionTheme::Tiles::page.index;
            IlionTheme::Tiles::Only({ key });
            IlionTheme::Tiles::page.forced = name;
            draw();
            IlionTheme::Tiles::page.forced.clear();
            IlionTheme::Tiles::Only({});
            if (IlionTheme::Tiles::page.index != before)
                return;
            IlionTheme::Tiles::Name(name);
            TileUnavailable(Lx("Not installed", "No instalado", "Não instalado", "Не установлен"));
        };
        if (which == swOverlay)
            one("FPS Overlay Enabled", "Overlay", [&]() { RenderFpsOverlaySettings(ctx); });
        if (which == swColour)
            one("Enable graphics enhancements", Lx("Colour", "Mejoras de color", "Cores", "Цвет"), [&]() { RenderGraphicsColorSettings(ctx); });
        if (which == swNeural)
            one("Enable Neural Rendering", "Neural Rendering",
            [&]()
            {
                if (DlssNr::Mochi::FilesPresentSeen())
                    RenderNeuralRendering(ctx);
            });
        if (which != swRay || (framed && !OpenRrUiAllowed(config)))
            return; // Clean Olive and Compact don't have Ray Reconstruction
        // OpenRR's own switch is the first control of its page
        IlionTheme::Tiles::page.limit = IlionTheme::Tiles::page.index + 1;
        IlionTheme::Tiles::page.forced = "Ray Reconstruction";
        const int before = IlionTheme::Tiles::page.index;
        if (IlionOpenRr::Get().install.loaded)
            RenderRayReconstructionTab(ctx);
        IlionTheme::Tiles::page.forced.clear();
        IlionTheme::Tiles::page.limit = 0;
        if (IlionTheme::Tiles::page.index == before)
        {
            IlionTheme::Tiles::Name("Ray Reconstruction");
            TileUnavailable(Lx("Not installed", "No instalado", "Não instalado", "Не установлен"));
        }
    };
    const auto HomeSwitches = [&]()
    {
        for (const int which : { swOverlay, swColour, swNeural, swRay })
            HomeSwitch(which);
    };
    // The pages of the white style: panels of rows, what is chosen at the left and how it goes at the right
    const auto WhiteSharpness = [&]()
    {
        SharpenMethodBlock();
        SharpenStrengthBlock();
        if (IsUpscalerActive(feature) && config->RcasEnabled.value_or(false) && config->SharpnessShader.value_or_default() == SharpenShader::OptiSharpen)
        {
            float texture = config->OptiSharpenTexture.value_or_default();
            IlionTheme::Tiles::Name(Lx("Texture", "Textura", "Textura", "Текстура"));
            if (IlionTheme::SliderFloat("##TileTexture", &texture, 0.0f, 3.0f, texture < 0.01f ? IlionTheme::Tiles::offOn[0] : "%.1f"))
                config->OptiSharpenTexture = texture;
        }
        TextureDetailBlock();
    };
    // Every present of the last seconds, each part in the colour of its rate
    const auto WhiteFrameTimes = [&](ImVec2 p, ImVec2 q)
    {
        const double ft = std::isfinite(ctx.frameTime) && ctx.frameTime > 0.0 ? ctx.frameTime : 0.0;
        const float top = InfoPanel(p, q, Lx("Frame time", "Tiempo por fotograma", "Tempo de quadro", "Время кадра"));
        const std::string now_ = ft > 0.0 ? StrFmt("%.1f ms", ft) : std::string("-");
        Text(fBold, 25.f, ImVec2(q.x - 24 - Measure(fBold, 25.f, now_.c_str()).x, p.y + 16), ft > 0.0 ? IlionTheme::FpsBand(1000.0 / ft) : pal::Text2, now_.c_str());
        static std::vector<double> line;
        line.clear();
        for (const double t : state.frameTimes)
            if (t > 0.0)
                line.push_back(t);
        const ImVec2 ga(p.x + 62, top + 22), gb(q.x - 24, q.y - 24);
        const double peak = line.empty() ? 0.0 : *std::max_element(line.begin(), line.end()), wanted = (std::max)(ft * 2.0, (std::min)(peak * 1.1, ft * 5.0));
        double step = 1.0;
        for (const double s : { 1.0, 2.0, 5.0, 10.0, 20.0, 50.0, 100.0, 250.0, 1000.0 })
        {
            step = s;
            if (s * 4.0 >= wanted)
                break;
        }
        const double high = (std::max)(step * 2.0, std::ceil(wanted / step) * step);
        const auto gy = [&](double v) { return gb.y - (gb.y - ga.y) * (float) (std::clamp(v, 0.0, high) / high); };
        for (double v = 0.0; v <= high + 0.001; v += step)
        {
            dl->AddLine(P(ga.x, gy(v)), P(gb.x, gy(v)), Col(pal::Line), 1.f);
            const std::string mark = StrFmt("%.0f", v);
            Text(fUi, 17.f, ImVec2(ga.x - 10 - Measure(fUi, 17.f, mark.c_str()).x, gy(v) - 9), pal::Text2, mark.c_str());
        }
        for (size_t i = 1; i < line.size(); i++)
        {
            const auto gx = [&](size_t k) { return ga.x + (gb.x - ga.x) * k / (float) (line.size() - 1); };
            dl->AddLine(P(gx(i - 1), gy(line[i - 1])), P(gx(i), gy(line[i])), Col(IlionTheme::FpsBand(1000.0 / line[i])), U(2.f));
        }
    };
    const auto WhiteHome = [&](ImVec2 p, ImVec2 q)
    {
        const float split = q.y - 268.f, third = (q.x - p.x - 32.f) / 3.f;
        TilePage("##WhiteHome", p, ImVec2(q.x, split - 16.f),
                 [&]()
                 {
                     const auto catalog = GatherUpscalers(feature);
                     if (upFamily < 0 || upFamily >= FamCount || !OfferedFamily(catalog, upFamily))
                         upFamily = catalog.current >= 0 ? catalog.current : FamFsr4;
                     auto& page = IlionTheme::Tiles::page;
                     FamilyBlock(catalog);
                     VariantBlock(catalog);
                     ModelBlock();
                     SharpenStrengthBlock();
                     page.panel = 1;
                     FgSwitchBlock([&]() { FgPart(1); });
                     FgSourceBlocks({ "FG Input", "FG Output", "FG Nvngx" });
                     FgPart(2);
                     page.panel = 2;
                     LatencyModeBlock();
                     LatencyTechBlocks({ "##llOutput" });
                     LimitBlock();
                     VsyncBlock();
                 },
                 0, false, { Lx("Upscaling", "Escalado", "Escala", "Масштабирование"), "Frame Generation", Lx("Low latency", "Baja latencia", "Baixa latência", "Низкая задержка") });
        WhiteFrameTimes(ImVec2(p.x, split), ImVec2(p.x + third * 2.f + 16.f, q.y));
        TilePage("##WhiteSwitches", ImVec2(p.x + third * 2.f + 32.f, split), q, HomeSwitches, 0, false, { Lx("Technologies", "Tecnologías", "Tecnologias", "Технологии") });
    };

    const auto HomePage = [&](ImVec2 p, ImVec2 q)
    {
        if (design == 3)
        {
            WhiteHome(p, q);
            return;
        }
        const float last = q.y - 142.f;
        TilePage("##TilesHome", p, ImVec2(q.x, last - 16.f), HomeTiles, 3, true);
        TilePage("##TilesHomeSwitches", ImVec2(p.x, last), q, HomeSwitches, 4);
    };

    // Upscaling: the technologies in a column, their settings beside it -----------------------------------------------
    const auto UpscalingPage = [&](ImVec2 p, ImVec2 q)
    {
        const auto catalog = GatherUpscalers(feature);
        if (upFamily < 0 || upFamily >= FamCount || !OfferedFamily(catalog, upFamily))
            upFamily = catalog.current >= 0 ? catalog.current : FamFsr4;

        if (design == 3)
        {
            const float left = p.x + (q.x - p.x - 16.f) * 0.5f, middle = p.y + 262.f;
            TilePage("##WhiteUp", p, ImVec2(left, q.y),
                     [&]()
                     {
                         if (rayUpscales)
                             IlionTheme::Tiles::page.group = Lx("Waits for Ray Reconstruction", "En espera de Ray Reconstruction", "Em espera de Ray Reconstruction", "Ждёт Ray Reconstruction");
                         PilotFor(IsUpscalerActive(feature), rayUpscales);
                         FamilyBlock(catalog);
                         IlionTheme::Tiles::page.group.clear();
                         VariantBlock(catalog);
                         ModelBlock();
                         WhiteSharpness();
                     },
                     0, false, { Lx("Upscaler", "Escalador", "Upscaler", "Апскейлер") });
            UpscalerDoctorPanel(ImVec2(left + 16.f, p.y), ImVec2(q.x, middle));
            QualityPanel(ImVec2(left + 16.f, middle + 16.f), q);
            return;
        }
        // As Frame Gen: what is chosen in two low rows, and under them its options and what the game asks for
        const float row = 172.f, second = p.y + row + 16.f, body = second + row + 16.f, half = p.x + (q.x - p.x - 16.f) * 0.5f;
        TilePage("##TilesUp", p, ImVec2(q.x, p.y + row),
                 [&]()
                 {
                     if (rayUpscales)
                         IlionTheme::Tiles::page.group = Lx("WAITS: RAY RECONSTRUCTION", "EN ESPERA: RAY RECONSTRUCTION", "EM ESPERA: RAY RECONSTRUCTION", "ЖДЁТ: RAY RECONSTRUCTION");
                     PilotFor(IsUpscalerActive(feature), rayUpscales);
                     FamilyBlock(catalog);
                     IlionTheme::Tiles::page.group.clear();
                     VariantBlock(catalog);
                     ModelBlock();
                 },
                 3);
        TilePage("##TilesSharp", ImVec2(p.x, second), ImVec2(q.x, second + row),
                 [&]()
                 {
                     SharpenMethodBlock();
                     SharpenStrengthBlock();
                     const bool opti = IsUpscalerActive(feature) && config->RcasEnabled.value_or(false) && config->SharpnessShader.value_or_default() == SharpenShader::OptiSharpen;
                     float texture = config->OptiSharpenTexture.value_or_default();
                     if (opti)
                     {
                         IlionTheme::Tiles::Name(Lx("Texture", "Textura", "Textura", "Текстура"));
                         if (IlionTheme::SliderFloat("##TileTexture", &texture, 0.0f, 3.0f, texture < 0.01f ? IlionTheme::Tiles::offOn[0] : "%.1f"))
                             config->OptiSharpenTexture = texture;
                     }
                     TextureDetailBlock();
                 },
                 IsUpscalerActive(feature) && config->RcasEnabled.value_or(false) && config->SharpnessShader.value_or_default() == SharpenShader::OptiSharpen ? 4 : 3);
        UpscalerDoctorPanel(ImVec2(p.x, body), ImVec2(half, q.y));
        QualityPanel(ImVec2(half + 16.f, body), q);
    };

    // The two pages of Upscaling, and the complete cards for who asked for them
    const auto UpscalingTabs = [&](ImVec2 at)
    {
        const char* names[] = { Lx("Upscaler", "Escalador", "Upscaler", "Апскейлер"), Lx("Resolution", "Resolución", "Resolução", "Разрешение"),
                                Lx("Expert", "Experto", "Avançado", "Эксперт") };
        const int count = designExpert ? 3 : 2;
        const float width = (x1 - x0 - 16.f * (count - 1)) / count;
        for (int i = 0; i < count; i++)
        {
            At(at.x + i * (width + 16.f), at.y);
            ImGui::PushID(i);
            if (TabKey("##upTab", names[i], ImVec2(width, 46.f), i == 2 ? designAdvanced[1] : !designAdvanced[1] && upscalingTab == i))
            {
                designAdvanced[1] = i == 2;
                if (i < 2)
                    upscalingTab = i;
            }
            // ILION decides the resolution: said without opening the page
            if (i == 1 && (config->UpscaleRatioOverrideEnabled.value_or_default() || config->QualityRatioOverrideEnabled.value_or_default()))
                IlionTheme::Tiles::Lamp(dl, P(at.x + i * (width + 16.f) + width - 22.f, at.y + 23.f), U(6.5f), pal::Yellow);
            ImGui::PopID();
        }
    };

    // Resolution: who decides the internal one, a ratio for each quality of the game, and Output Scaling
    const auto ResolutionTiles = [&]()
    {
        auto& page = IlionTheme::Tiles::page;
        const bool ownNow = IsUpscalerActive(feature) && feature->RenderWidth() > 0;
        const unsigned outW = ownNow ? feature->DisplayWidth() : rayUpscales ? rayNow.telemetry.outputW : state.currentSwapchainDesc.BufferDesc.Width;
        const unsigned outH = ownNow ? feature->DisplayHeight() : rayUpscales ? rayNow.telemetry.outputH : state.currentSwapchainDesc.BufferDesc.Height;
        const unsigned inW = ownNow ? feature->RenderWidth() : rayUpscales ? rayNow.telemetry.renderW : 0;
        const unsigned inH = ownNow ? feature->RenderHeight() : rayUpscales ? rayNow.telemetry.renderH : 0;
        const float seen = inW > 0 ? (float) outW / (float) inW : 0.0f;
        const auto near_ = [&](float asked) { return seen > 0.0f && std::fabs(seen - asked) <= asked * 0.03f; };

        const float least = config->ExtendedLimits.value_or_default() ? 0.1f : 1.0f, most = config->ExtendedLimits.value_or_default() ? 6.0f : 3.0f;
        page.panel = 0;
        const int mode = config->UpscaleRatioOverrideEnabled.value_or_default() ? 1 : config->QualityRatioOverrideEnabled.value_or_default() ? 2 : 0;
        const char* who[] = { Lx("Game", "Juego", "Jogo", "Игра"), "ILION", Lx("By mode", "Por modo", "Por modo", "По режиму") };
        const int picked = IlionTheme::Tiles::Choice("##TileRatioWho", Lx("Who decides", "Quién decide", "Quem decide", "Кто решает"), who, 3, mode);
        if (picked >= 0)
        {
            config->UpscaleRatioOverrideEnabled = picked == 1;
            config->QualityRatioOverrideEnabled = picked == 2;
        }
        IlionTheme::Tiles::Name(Lx("Scale factor", "Factor de escala", "Fator de escala", "Коэффициент"));
        float ratio = config->UpscaleRatioOverrideValue.value_or_default();
        ImGui::BeginDisabled(mode != 1);
        if (IlionTheme::SliderFloat("##TileRatio", &ratio, least, most, "%.2fx"))
            config->UpscaleRatioOverrideValue = ratio;
        ImGui::EndDisabled();
        // What the game is told, worked out as it is when it asks
        IlionTheme::Tiles::Fact(Lx("That factor gives", "Con ese factor", "Com esse fator", "С этим коэфф."),
                                mode == 1 && ratio >= least && outW > 0 ? StrFmt("%ux%u", (unsigned) ((float) outW / ratio), (unsigned) ((float) outH / ratio)).c_str() : "-",
                                mode == 1 ? IlionTheme::InfoAmber : pal::Text2);
        IlionTheme::Tiles::Fact(Lx("The game sends", "El juego envía", "O jogo envia", "Игра передаёт"), inW > 0 ? StrFmt("%ux%u", inW, inH).c_str() : "-",
                                inW > 0 ? IlionTheme::InfoAmber : pal::Text2);

        const std::array<CustomOptional<float>*, 6> ratios = { &config->QualityRatio_DLAA, &config->QualityRatio_UltraQuality, &config->QualityRatio_Quality,
                                                               &config->QualityRatio_Balanced, &config->QualityRatio_Performance, &config->QualityRatio_UltraPerformance };
        const bool applied = mode == 1 ? near_(ratio) : std::any_of(ratios.begin(), ratios.end(), [&](auto* r) { return near_(r->value_or_default()); });
        const ImVec4 lamp = seen <= 0.0f ? pal::Dim : mode == 0 || applied ? IlionTheme::PilotOn : pal::Yellow;
        IlionTheme::Tiles::Fact(Lx("State", "Estado", "Estado", "Состояние"),
                                seen <= 0.0f ? Lx("Nothing upscales now", "Nada escala ahora", "Nada escala agora", "Сейчас не масштабируется")
                                : mode == 0  ? Lx("The game's own", "La del juego", "A do jogo", "Как в игре")
                                : applied    ? Lx("Applied", "Aplicado", "Aplicado", "Применено")
                                : framed     ? Lx("Restart the game", "Reinicia el juego", "Reinicie o jogo", "Нужен перезапуск")
                                             : Lx("Change the game's quality or restart", "Cambia la calidad o reinicia", "Mude a qualidade ou reinicie", "Смените качество или перезапустите"),
                                seen > 0.0f && mode != 0 && !applied ? pal::Yellow : pal::Text, &lamp);

        page.panel = 1;
        const char* quality[] = { Lx("Native", "Nativo", "Nativo", "Нативное"), TrL("Ultra Quality"), TrL("Quality"), TrL("Balanced"), TrL("Performance"), TrL("Ultra Performance") };
        if (framed && IlionTheme::Tiles::page.panels.size() > 2) // narrow rows: the two long names of Russian
        {
            quality[4] = Lx(quality[4], quality[4], quality[4], "Произв.");
            quality[5] = Lx(quality[5], quality[5], quality[5], "Ультрапроизв.");
            quality[1] = Lx(quality[1], quality[1], quality[1], "Ультракач.");
        }
        ImGui::BeginDisabled(mode != 2);
        for (int i = 0; i < 6; i++)
        {
            IlionTheme::Tiles::Name(quality[i]);
            ImGui::PushID(i);
            float value = ratios[i]->value_or_default();
            if (IlionTheme::SliderFloat("##TileQuality", &value, least, most, "%.2fx"))
                *ratios[i] = value;
            ImGui::PopID();
        }
        ImGui::EndDisabled();

        // Output Scaling: the upscaler's target over (or under) the screen's, brought back to it by a filter. Applied when
        // the control is released: the upscaler starts again
        page.panel = compact ? 0 : 2;
        const bool fits = ownNow && (feature->LowResMV() || feature->RenderWidth() == feature->DisplayWidth()) && feature->RenderWidth() <= feature->DisplayWidth();
        const auto apply = [&]()
        {
            if (config->OutputScalingMultiplier.value_or(1.5f) < 1.0f && config->OutputScalingDownscaler.value_or_default() > Scaler::Bicubic)
                config->OutputScalingDownscaler = Scaler::FSR1;
            _ssRatio = 0.0f; // the complete card reads it again
            state.newBackend = feature->GetUpscalerType() == Upscaler::DLSSD ? Upscaler::DLSSD : currentBackend;
            MARK_ALL_BACKENDS_CHANGED();
            SetApplied(Apply::Reinit);
        };
        ImGui::BeginDisabled(!fits);
        bool on = config->OutputScalingEnabled.value_or_default();
        const char* states[] = { IlionTheme::Tiles::offOn[0], IlionTheme::Tiles::offOn[1] };
        const int turned = IlionTheme::Tiles::Choice("##TileSs", "Output Scaling", states, 2, on ? 1 : 0);
        if (turned >= 0)
        {
            on = turned == 1;
            config->OutputScalingEnabled = on;
            apply();
        }
        static float dragged = 0.0f;
        float multiplier = dragged > 0.0f ? dragged : config->OutputScalingMultiplier.value_or(1.5f);
        ImGui::BeginDisabled(!on);
        IlionTheme::Tiles::Name(Lx("Factor", "Factor", "Fator", "Коэффициент"));
        if (IlionTheme::SliderFloat("##TileSsRatio", &multiplier, 0.5f, 3.0f, "%.2fx"))
            dragged = multiplier;
        if (ImGui::IsItemDeactivatedAfterEdit() && dragged > 0.0f)
        {
            config->OutputScalingMultiplier = std::round(dragged * 100.0f) / 100.0f;
            dragged = 0.0f;
            apply();
        }
        static const std::pair<Scaler, const char*> filters[] = { { Scaler::FSR1, "FSR1" }, { Scaler::Bicubic, "Bicubic" }, { Scaler::Lanczos3, "Lanczos3" }, { Scaler::Magic, "MAGIC" } };
        const Scaler filter = config->OutputScalingDownscaler.value_or_default();
        const char* filterName = "FSR1";
        for (const auto& [id, name] : filters)
            if (id == filter)
                filterName = name;
        IlionTheme::Tiles::Name(Lx("Filter", "Filtro", "Filtro", "Фильтр"));
        if (IlionTheme::BeginCombo("##TileSsFilter", filterName))
        {
            for (const auto& [id, name] : filters)
            {
                ImGui::BeginDisabled(multiplier < 1.0f && id > Scaler::Bicubic); // only those two enlarge
                if (ImGui::Selectable(name, id == filter) && id != filter)
                {
                    config->OutputScalingDownscaler = id;
                    apply();
                }
                ImGui::EndDisabled();
            }
            ImGui::EndCombo();
        }
        ImGui::EndDisabled();
        ImGui::EndDisabled();
        IlionTheme::Tiles::Fact(Lx("Upscales to", "Escala hasta", "Escala até", "Масштаб до"),
                                on && fits ? StrFmt("%ux%u", (unsigned) (outW * multiplier), (unsigned) (outH * multiplier)).c_str() : "-", on && fits ? IlionTheme::InfoCyan : pal::Text2);
    };
    const auto ResolutionPage = [&](ImVec2 p, ImVec2 q)
    {
        if (compact)
        {
            TilePage("##TilesResolution", p, q, ResolutionTiles, 0, false,
                     { Lx("Internal and output resolution", "Resolución interna y de salida", "Resolução interna e de saída", "Внутреннее и выходное"), Lx("Factor by mode", "Factor por modo", "Fator por modo", "По режимам") });
            return;
        }
        TilePage("##TilesResolution", p, q, ResolutionTiles, 0, false,
                 { Lx("Internal resolution", "Resolución interna", "Resolução interna", "Внутреннее разрешение"), Lx("Factor by mode", "Factor por modo", "Fator por modo", "По режимам"),
                   "Output Scaling" });
    };

    // What goes in, who generates and how many, in one row; then the switch and the limit; under them how it goes and what
    // to do about it. The dynamic MFG and the settings of each generator stay in the complete card (Expert)
    const auto FrameGenPage = [&](ImVec2 p, ImVec2 q)
    {
        const float row = 172.f, second = p.y + row + 16.f, body = second + row + 16.f, half = p.x + (q.x - p.x - 16.f) * 0.5f;
        if (design == 3)
        {
            const float left = p.x + (q.x - p.x - 16.f) * 0.5f, middle = p.y + (q.y - p.y - 16.f) * 0.5f;
            TilePage("##WhiteFg", p, ImVec2(left, q.y),
                     [&]()
                     {
                         FgSwitchBlock([&]() { FgPart(1); });
                         FgSourceBlocks({ "FG Input", "FG Output", "FG Nvngx", "FG Nvngx Replacement" });
                         if (IlionDynamicMfg::DynamicEnabled())
                             IlionTheme::Tiles::page.group = Lx("Dynamic MFG is on", "MFG dinámico activo", "MFG dinâmico ativo", "Динамический MFG включён");
                         FgPart(2);
                         IlionTheme::Tiles::page.group.clear();
                         LimitBlock();
                         VsyncBlock();
                     },
                     0, false, { "Frame Generation" });
            FgDoctorPanel(ImVec2(left + 16.f, p.y), ImVec2(q.x, middle));
            FgAdvicePanel(ImVec2(left + 16.f, middle + 16.f), q);
            return;
        }
        TilePage("##TilesFgSource", p, ImVec2(q.x, p.y + row),
                 [&]()
                 {
                     FgSourceBlocks({ "FG Input", "FG Output", "FG Nvngx", "FG Nvngx Replacement" });
                     if (IlionDynamicMfg::DynamicEnabled())
                         IlionTheme::Tiles::page.group = Lx("DYNAMIC MFG IS ON", "MFG DINÁMICO ACTIVO", "MFG DINÂMICO ATIVO", "ДИНАМИЧЕСКИЙ MFG ВКЛЮЧЁН");
                     FgPart(2);
                 },
                 4);
        TilePage("##TilesFgSwitch", ImVec2(p.x, second), ImVec2(q.x, second + row),
                 [&]()
                 {
                     FgSwitchBlock([&]() { FgPart(1); });
                     LimitBlock();
                 },
                 2);
        FgDoctorPanel(ImVec2(p.x, body), ImVec2(half, q.y));
        FgAdvicePanel(ImVec2(half + 16.f, body), q);
    };

    // What cuts the wait first: the technology across the page, then its mode and input, V-Sync and the limit, and where the
    // time of each frame goes
    const auto LatencyPage = [&](ImVec2 p, ImVec2 q)
    {
        if (design == 3)
        {
            const float left = p.x + (q.x - p.x - 16.f) * 0.5f;
            TilePage("##WhiteLat", p, ImVec2(left, q.y),
                     [&]()
                     {
                         const bool forced = config->FN_ForceReflex.value_or_default() != ForceReflex::InGame, regulated = IlionRegulator::CurrentLevel() != IlionRegulator::Off;
                         if (forced || regulated)
                             IlionTheme::Tiles::page.group =
                                 forced && regulated ? Lx("Forced, with the regulator (Expert)", "Forzado y con regulador (Experto)", "Forçado e com regulador (Avançado)", "Принудит. и регулятор (Эксперт)")
                                 : forced ? Lx("Forced state (Expert)", "Estado forzado (Experto)", "Estado forçado (Avançado)", "Принудительно (Эксперт)")
                                          : Lx("Regulator in use (Expert)", "Regulador en uso (Experto)", "Regulador em uso (Avançado)", "Регулятор (Эксперт)");
                         LatencyModeBlock();
                         IlionTheme::Tiles::page.group.clear();
                         LatencyTechBlocks({ "##llOutput" });
                         LatencyTechBlocks({ "##llInput" });
                         LimitBlock();
                         VsyncBlock();
                     },
                     0, false, { Lx("Low latency", "Baja latencia", "Baixa latência", "Низкая задержка") });
            TimingPanel(ImVec2(left + 16.f, p.y), q);
            return;
        }
        const float row = 172.f, second = p.y + row + 16.f, body = second + row + 16.f;
        TilePage("##TilesLat", p, ImVec2(q.x, p.y + row),
                 [&]()
                 {
                     // What only the complete card shows is said here while it is in use
                     const bool forced = config->FN_ForceReflex.value_or_default() != ForceReflex::InGame;
                     const bool regulated = IlionRegulator::CurrentLevel() != IlionRegulator::Off;
                     LatencyTechBlocks({ "##llInput" });
                     LatencyTechBlocks({ "##llOutput" });
                     if (forced || regulated)
                         IlionTheme::Tiles::page.group =
                             forced && regulated ? Lx("FORCED + REGULATOR (EXPERT)", "FORZADO + REGULADOR (EXPERTO)", "FORÇADO + REGULADOR (AVANÇADO)", "ПРИНУДИТ. + РЕГУЛЯТОР (ЭКСПЕРТ)")
                             : forced ? Lx("FORCED STATE (EXPERT)", "ESTADO FORZADO (EXPERTO)", "ESTADO FORÇADO (AVANÇADO)", "ПРИНУДИТЕЛЬНО (ЭКСПЕРТ)")
                                      : Lx("REGULATOR IN USE (EXPERT)", "REGULADOR EN USO (EXPERTO)", "REGULADOR EM USO (AVANÇADO)", "РЕГУЛЯТОР (ЭКСПЕРТ)");
                     LatencyModeBlock();
                     IlionTheme::Tiles::page.group.clear();
                 },
                 3);
        TilePage("##TilesLatPace", ImVec2(p.x, second), ImVec2(q.x, second + row),
                 [&]()
                 {
                     VsyncBlock();
                     LimitBlock();
                 },
                 2);
        TimingPanel(ImVec2(p.x, body), q);
    };

    const auto ImageTiles = [&]()
    {
        IlionTheme::Tiles::Never({ "Reset all" });
        IlionTheme::Tiles::page.panel = 0;
        RenderGraphicsColorSettings(ctx);
        {
            // The picture without the adjustments: its left half, or the whole of it
            const char* views[] = { IlionTheme::Tiles::offOn[0], Lx("Half", "Mitad", "Metade", "Половина"), Lx("Original", "Original", "Original", "Оригинал") };
            ImGui::BeginDisabled(!config->GfxEnabled.value_or_default());
            const int view = IlionTheme::Tiles::Choice("##TileCompare", Lx("Compare", "Comparar", "Comparar", "Сравнить"), views, 3,
                                                       ImageAdjust::bypass ? 2 : ImageAdjust::compareSplit ? 1 : 0);
            ImGui::EndDisabled();
            if (view >= 0)
            {
                ImageAdjust::compareSplit = view == 1;
                ImageAdjust::bypass = view == 2;
            }
        }
        IlionTheme::Tiles::page.panel = 1;
        RenderGraphicsAdvancedSettings(ctx);
        IlionTheme::Tiles::Never({});
        SharpenMethodBlock();
        SharpenStrengthBlock();
        IlionTheme::Tiles::Only({ "Force Anisotropic Filtering" });
        RenderApiAndTextureSettings(ctx);
        IlionTheme::Tiles::Only({});
        TextureDetailBlock("Mipmap Bias");
        IlionTheme::Tiles::Only({ "Reset all" });
        IlionTheme::Tiles::page.forced = Lx("All the colours", "Todos los colores", "Todas as cores", "Все цвета");
        RenderGraphicsColorSettings(ctx);
        IlionTheme::Tiles::Only({});
    };

    // Every setting of the picture in one page: its colour, how sharp it is and its textures
    const auto PictureTiles = [&]()
    {
        auto& page = IlionTheme::Tiles::page;
        page.open = true;
        IlionTheme::Tiles::Never({ "Reset all" });
        page.panel = 0;
        RenderGraphicsColorSettings(ctx);
        IlionTheme::Tiles::Never({});
        IlionTheme::Tiles::Only({ "Reset all" });
        page.forced = Lx("All the colours", "Todos los colores", "Todas as cores", "Все цвета");
        RenderGraphicsColorSettings(ctx);
        IlionTheme::Tiles::Only({});

        page.panel = compact ? 0 : 1; // Compact has two panels
        {
            const char* views[] = { IlionTheme::Tiles::offOn[0], Lx("Half", "Mitad", "Metade", "Половина"), Lx("Original", "Original", "Original", "Оригинал") };
            ImGui::BeginDisabled(!config->GfxEnabled.value_or_default());
            const int view = IlionTheme::Tiles::Choice("##TileCompare", Lx("Compare", "Comparar", "Comparar", "Сравнить"), views, 3,
                                                       ImageAdjust::bypass ? 2 : ImageAdjust::compareSplit ? 1 : 0);
            ImGui::EndDisabled();
            IlionTheme::Tiles::Explain(Lx("The picture without the colour adjustments: its left half, or the whole of it", "La imagen sin los ajustes de color: su mitad izquierda o entera",
                                          "A imagem sem os ajustes de cor: a metade esquerda ou inteira", "Картинка без настроек цвета: левая половина или вся"));
            if (view >= 0)
            {
                ImageAdjust::compareSplit = view == 1;
                ImageAdjust::bypass = view == 2;
            }
        }
        RenderGraphicsAdvancedSettings(ctx);
        SharpenStrengthBlock();
        IlionTheme::Tiles::Explain(Lx("Moving it, ILION sets the sharpness and not the game", "Al moverla, la nitidez la decide ILION y no el juego", "Ao movê-la, a nitidez é decidida pelo ILION", "Если сдвинуть, резкость задаёт ILION, а не игра"));
        if (IsUpscalerActive(feature))
        {
            IlionTheme::Tiles::Never({ "Override", "Strength" });
            RenderActiveImageSettings(ctx);
            IlionTheme::Tiles::Never({});
        }
        else
        {
            IlionTheme::Tiles::Name(Lx("Method", "Método", "Método", "Метод"));
            TileUnavailable(Lx("Needs an active upscaler", "Con un escalador activo", "Com um upscaler ativo", "Нужен активный апскейлер"));
        }

        page.panel = compact ? 1 : 2;
        TextureDetailBlock();
        IlionTheme::Tiles::Explain(Lx("Left, sharper in the distance; right, softer. Applied when the resolution or the quality changes", "A la izquierda, más nítidas a lo lejos; a la derecha, más suaves. Se aplica al cambiar la resolución o la calidad",
                                      "À esquerda, mais nítidas ao longe; à direita, mais suaves. Aplica-se ao mudar a resolução ou a qualidade", "Влево — чётче вдали, вправо — мягче. Применяется при смене разрешения или качества"));
        IlionTheme::Tiles::Never({ "Mipmap Bias##2", "Set", "Reset" });
        RenderApiAndTextureSettings(ctx);
        IlionTheme::Tiles::Never({});
        IlionTheme::Tiles::Fact(Lx("Textures now", "Texturas ahora", "Texturas agora", "Текстуры сейчас"),
                                state.lastMipBias > 99.0f || state.lastMipBias <= state.lastMipBiasMax - 1000.0f ? "-" : StrFmt("%.2f / %.2f", state.lastMipBias, state.lastMipBiasMax).c_str(), pal::Text2);
        page.open = false;
    };

    const auto NeuralTiles = [&]()
    {
        for (const char* key : { "##NrStyle", "##NrIntensity", "##NrStructure", "##NrDetail", "##NrColour", "##NrReuse" })
            IlionTheme::Tiles::page.panelOf[key] = 1;
        IlionTheme::Tiles::Only({ "Enable Neural Rendering", "##NrVersion", "##NrModel", "##NrPlace", "##NrScale", "##NrPasses", "##NrStyle", "##NrIntensity",
                                  "##NrStructure", "##NrDetail", "##NrColour", "##NrReuse" });
        RenderNeuralRendering(ctx);
        IlionTheme::Tiles::Only({});
    };

    const auto RayTiles = [&]()
    {
        // In the order of the source: 4 settings, the mask and its 3, 6 guides, 2 of the execution and the blocked host
        IlionTheme::Tiles::page.byOrder = { 0, 0, 0, 0, 2, 2, 2, 2, 1, 1, 1, 1, 1, 1, 0, 0, -1 };
        IlionTheme::Tiles::page.forced = "Ray Reconstruction";
        RenderRayReconstructionTab(ctx);
        IlionTheme::Tiles::page.byOrder.clear();
        IlionTheme::Tiles::page.forced.clear();
        if (IlionTheme::Tiles::page.index > 0)
            return;
        // Not installed here: the same page, without use
        for (const char* name : { "Ray Reconstruction", Lx("Network mode", "Modo de red", "Modo da rede", "Режим сети"),
                                  Lx("Depth", "Profundidad", "Profundidade", "Глубина"), "Backend" })
        {
            IlionTheme::Tiles::Name(name);
            TileUnavailable(Lx("OpenRR is not installed", "OpenRR no está instalado", "OpenRR não está instalado", "OpenRR не установлен"));
        }
    };

    // ReShade: its effects with their settings at the left, adding more and its state at the right
    const auto ReShadePage = [&](ImVec2 p, ImVec2 q)
    {
        reshadePanelOpen = false; // here it is the page itself
        IlionReShade::Poll();
        const auto shade = IlionReShade::Get();
        const bool works = shade.moduleFound && shade.registered && shade.runtime;
        if (!shade.moduleFound)
        {
            // Not in this game: how to have it in three steps, and what it brings
            const float middle = p.y + 330.f;
            const bool vulkan = state.api == Vulkan || state.swapchainApi == Vulkan;
            const float top = InfoPanel(p, ImVec2(q.x, middle), Lx("ReShade is not in this game", "ReShade no está en este juego", "ReShade não está neste jogo", "В этой игре нет ReShade"),
                                        Lx("optional", "opcional", "opcional", "необязательно"));
            const char* steps[3][2] = {
                { Lx("Close the game", "Cierra el juego", "Feche o jogo", "Закройте игру"), Lx("Nothing is lost", "No pierdes nada", "Nada se perde", "Ничего не потеряется") },
                { Lx("Install it", "Instálalo", "Instale", "Установите"),
                  vulkan ? Lx("ReShade's own setup: Vulkan, with add-ons", "El instalador de ReShade: Vulkan, con add-ons", "O instalador do ReShade: Vulkan, com add-ons", "Установщик ReShade: Vulkan, с add-on")
                         : Lx("Run Instalar_ReShade.bat", "Ejecuta Instalar_ReShade.bat", "Execute Instalar_ReShade.bat", "Запустите Instalar_ReShade.bat") },
                { Lx("Come back", "Vuelve a entrar", "Volte ao jogo", "Вернитесь в игру"), Lx("Its effects appear here", "Sus efectos salen aquí", "Os efeitos aparecem aqui", "Эффекты появятся здесь") },
            };
            const float width = (q.x - p.x - 48.f - 32.f) / 3.f;
            for (int i = 0; i < 3; i++)
            {
                const float x = p.x + 24.f + i * (width + 16.f), y0 = top + 20.f, y1 = middle - 20.f;
                dl->AddRectFilled(P(x, y0), P(x + width, y1), Col(pal::Field), IlionTheme::shellRound);
                dl->AddCircleFilled(P(x + width * 0.5f, y0 + 52), U(27.f), Col(pal::Green));
                fitCentred(fBold, 30.f, 20.f, ImVec2(x, y0 + 36), ImVec2(x + width, y0 + 68), IlionTheme::OnAccent, StrFmt("%d", i + 1).c_str());
                fitCentred(fBold, 26.f, 16.f, ImVec2(x + 14, y0 + 96), ImVec2(x + width - 14, y0 + 128), pal::Text, steps[i][0]);
                fitCentred(fUi, 21.f, 13.f, ImVec2(x + 14, y0 + 136), ImVec2(x + width - 14, y0 + 164), pal::Text2, steps[i][1]);
            }
            const float body = InfoPanel(ImVec2(p.x, middle + 16.f), q, Lx("What you will have", "Lo que tendrás", "O que você terá", "Что вы получите"));
            const char* effects[6][2] = {
                { "Fake HDR", Lx("The look of HDR on any screen", "Aspecto HDR en cualquier pantalla", "Visual HDR em qualquer tela", "Вид HDR на любом экране") },
                { "Lightroom", Lx("Colour and tone, in one effect", "Color y tono en un solo efecto", "Cor e tom em um só efeito", "Цвет и тон в одном эффекте") },
                { "Lift Gamma Gain", Lx("Shadows, midtones and lights", "Sombras, medios y luces", "Sombras, médios e luzes", "Тени, полутона и света") },
                { "Tonemap", Lx("Gamma and exposure", "Gamma y exposición", "Gama e exposição", "Гамма и экспозиция") },
                { "LumaSharpen", Lx("A sharper picture", "Imagen más nítida", "Imagem mais nítida", "Более чёткая картинка") },
                { "Deband", Lx("Skies without bands", "Cielos sin franjas", "Céus sem faixas", "Небо без полос") },
            };
            const float half = (q.x - p.x) * 0.5f, each = (q.y - 14.f - body - 8.f) / 3.f;
            for (int i = 0; i < 6; i++)
            {
                const float x = p.x + 24.f + (i % 2) * half, y = body + 8.f + (i / 2) * each + each * 0.5f;
                Text(fBold, 24.f, ImVec2(x, y - 28), pal::Text, effects[i][0]);
                Text(fUi, 20.f, ImVec2(x, y + 4), pal::Text2, effects[i][1]);
            }
            return;
        }
        const float half = std::floor(p.x + (q.x - p.x - 16.f) * 0.55f);
        const auto side = [&](const char* id, ImVec2 a, ImVec2 b, const char* title, int part)
        {
            dl->AddRectFilled(P(a), P(b), Col(pal::Panel), IlionTheme::shellCardRound);
            Text(fBold, 25.f, ImVec2(a.x + 24, a.y + 16), IlionTheme::Heading(), title);
            if (part == 1)
            {
                const ImVec4 lamp = works ? (shade.effectsOn ? IlionTheme::PilotOn : IlionTheme::PilotOff) : shade.moduleFound ? pal::Yellow : pal::Dim;
                const char* word = !shade.moduleFound ? Lx("Not installed", "No instalado", "Não instalado", "Не установлен")
                                   : !works           ? Lx("Waiting", "En espera", "Em espera", "Ожидание")
                                   : shade.effectsOn  ? IlionTheme::Tiles::offOn[1] : IlionTheme::Tiles::offOn[0];
                Text(fBold, 20.f, ImVec2(b.x - 48 - Measure(fBold, 20.f, word).x, a.y + 19), pal::Text, word);
                IlionTheme::Tiles::Lamp(dl, P(ImVec2(b.x - 28, a.y + 30)), U(6.5f), Tone(lamp));
            }
            dl->AddLine(P(a.x + 24, a.y + 58), P(b.x - 24, a.y + 58), Col(pal::Line), 1.f);
            if (part == 1 && !works)
            {
                fitCentred(fBold, 27.f, 16.f, ImVec2(a.x + 20, (a.y + b.y) * 0.5f - 34), ImVec2(b.x - 20, (a.y + b.y) * 0.5f), pal::Text,
                           shade.moduleFound ? Lx("ReShade is starting", "ReShade está arrancando", "ReShade está iniciando", "ReShade запускается")
                                             : Lx("ReShade is not in this game", "ReShade no está en este juego", "ReShade não está neste jogo", "В этой игре нет ReShade"));
                fitCentred(fUi, 20.f, 14.f, ImVec2(a.x + 20, (a.y + b.y) * 0.5f + 6), ImVec2(b.x - 20, (a.y + b.y) * 0.5f + 36), pal::Text2,
                           Lx("Its effects appear here", "Aquí saldrán sus efectos", "Seus efeitos aparecem aqui", "Здесь появятся эффекты"));
                return;
            }
            PushContentStyle();
            ImGui::PushFont(fUi, U(20.f));
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, Sz(12.f, 10.f));
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, Sz(12.f, 11.f));
            if (BeginArea(id, ImVec2(a.x + 24, a.y + 72), ImVec2(b.x - 16, b.y - 16)))
            {
                reshadePanelPart = part;
                RenderReShadePanel(ctx);
                reshadePanelPart = 0;
            }
            ImGui::EndChild();
            ImGui::PopStyleVar(3);
            ImGui::PopFont();
            PopContentStyle();
        };
        side("##ReShadeEffects", p, ImVec2(half, q.y), Lx("Effects", "Efectos", "Efeitos", "Эффекты"), 1);
        side("##ReShadeMore", ImVec2(half + 16, p.y), q, Lx("Add and state", "Añadir y estado", "Adicionar e estado", "Добавить и состояние"), 2);
    };

    // The overlay in one page: its settings, and everything it can show with a switch each. A type sets the switches;
    // moving one of the first panel turns the type into Custom
    const auto OverlayTiles = [&]()
    {
        for (const char* key : { "Frame times", "Frame time graph", "Upscaler time", "Upscaler time graph", "Ray Reconstruction##element", "Reflex timings##element",
                                 "ILION estimated latency##element", "1% low (last 300 frames)" })
            IlionTheme::Tiles::page.panelOf[key] = 1;
        for (const char* key : { "GPU usage", "GPU temperature", "GPU hotspot", "VRAM used / total", "GPU power", "CPU usage", "CPU temperature", "CPU power", "RAM used" })
            IlionTheme::Tiles::page.panelOf[key] = compact ? 1 : 2;
        IlionTheme::Tiles::page.open = true;
        RenderFpsOverlaySettings(ctx);
        IlionTheme::Tiles::page.open = false;
        IlionTheme::Tiles::Only({ "key11" });
        IlionTheme::Tiles::page.forced = Lx("Key", "Tecla", "Tecla", "Клавиша");
        RenderKeybindSettings(ctx);
        IlionTheme::Tiles::page.forced.clear();
        IlionTheme::Tiles::Only({});
    };

    const auto MenuTiles = [&]()
    {
        if (design != 0)
        {
            bool on = config->MenuDoctor.value_or_default();
            IlionTheme::Tiles::Name(Lx("Doctor", "Doctor", "Doutor", "Доктор"));
            if (IlionTheme::Tiles::Switch("##TileDoctor", &on))
            {
                config->MenuDoctor = on;
                config->SaveMenuPreferences();
            }
        }
        {
            // Its middle is the style as it is
            float ground = config->MenuGround.value_or_default() * 100.0f;
            IlionTheme::Tiles::Name(compact ? Lx("Ground", "Fondo", "Fundo", "Фон") : Lx("Ground: dark - light", "Fondo: oscuro - claro", "Fundo: escuro - claro", "Фон: темнее - светлее"));
            const char* format = std::fabs(ground) < 2.5f ? Lx("Of the style", "El del estilo", "Do estilo", "Как в стиле") : "%+.0f";
            if (IlionTheme::SliderFloat("##TileGround", &ground, -100.0f, 100.0f, format))
                config->MenuGround = std::fabs(ground) < 2.5f ? 0.0f : ground * 0.01f;
            if (ImGui::IsItemDeactivatedAfterEdit())
                config->SaveMenuPreferences();
        }
        IlionTheme::Tiles::Never({ ShellText("Interface", "Interfaz", "Interface", "Интерфейс") }); // the styles have their panel
        RenderThemeSettings(ctx);
        IlionTheme::Tiles::Never({});
        RenderMenuScaleSettings(ctx);
        IlionTheme::Tiles::Name(Lx("Language", "Idioma", "Idioma", "Язык"));
        RenderLanguageSelector(config);
        IlionTheme::Tiles::page.panel = 1;
        RenderKeybindSettings(ctx);
    };

    // A style in small, drawn with its own colours and places
    const auto StylePicture = [&](ImVec2 p, ImVec2 q, int style)
    {
        const auto hex = [](unsigned c, float a = 1.f) { return Col(ImVec4(((c >> 16) & 255) / 255.f, ((c >> 8) & 255) / 255.f, (c & 255) / 255.f, 1.f), a); };
        struct Colours
        {
            unsigned ground, panel, line, accent, text, chosen;
        };
        static const Colours all[] = { { 0x090A0A, 0x0F1110, 0x35403A, 0xB0FF1A, 0x9EABA0, 0xFF7A1A }, { 0x14170F, 0x1B1F15, 0x454E33, 0xB5C95A, 0xA3A88C, 0xC98240 },
                                       { 0x101213, 0x1F2326, 0x1F2326, 0xA6D97A, 0xC3CAC4, 0xFFC83D }, { 0x0B0F16, 0x1A2230, 0x1A2230, 0x74ABFF, 0xC2CCDD, 0x74E07A },
                                       { 0xBDC3C5, 0xD8DCDC, 0xAAB1B4, 0xAD3800, 0x1B2023, 0x1B2023 } };
        const auto& c = all[style];
        const float w = q.x - p.x, h = q.y - p.y;
        const auto at = [&](float x, float y) { return P(p.x + w * x, p.y + h * y); };
        const auto box = [&](float x0_, float y0_, float x1_, float y1_, unsigned fill, bool edge)
        {
            dl->AddRectFilled(at(x0_, y0_), at(x1_, y1_), hex(fill), U(style > 1 ? 4.f : 1.5f));
            if (edge)
                dl->AddRect(at(x0_, y0_), at(x1_, y1_), hex(c.line), U(style > 1 ? 4.f : 1.5f), 0, 1.f);
        };
        dl->AddRectFilled(P(p), P(q), hex(c.ground), U(8.f));
        if (style == 4)
        {
            // Its line of names, the chain and three panels of rows
            for (int i = 0; i < 6; i++)
                dl->AddRectFilled(at(0.05f + i * 0.095f, 0.085f), at(0.115f + i * 0.095f, 0.115f), hex(c.text, i == 0 ? 1.f : 0.5f), 1.f);
            dl->AddRectFilled(at(0.05f, 0.14f), at(0.115f, 0.16f), hex(c.accent));
            dl->AddRectFilled(at(0.82f, 0.06f), at(0.96f, 0.15f), hex(c.accent), U(1.5f));
            for (int i = 0; i < 5; i++)
            {
                const float x = 0.04f + i * 0.19f;
                dl->AddRectFilled(at(x, 0.23f), at(x + 0.155f, 0.42f), hex(i == 2 ? c.chosen : c.panel), U(1.5f));
                dl->AddRectFilled(at(x + 0.02f, 0.30f), at(x + 0.09f, 0.35f), hex(i == 2 ? c.panel : c.text, 0.85f), 1.f);
                if (i < 4)
                    dl->AddTriangleFilled(at(x + 0.163f, 0.30f), at(x + 0.163f, 0.35f), at(x + 0.182f, 0.325f), hex(c.accent));
            }
            for (int i = 0; i < 3; i++)
            {
                const float x = 0.04f + i * 0.313f;
                dl->AddRectFilled(at(x, 0.49f), at(x + 0.294f, 0.93f), hex(c.panel), U(1.5f));
                for (int row = 0; row < 3; row++)
                {
                    const float y = 0.57f + row * 0.125f;
                    dl->AddRectFilled(at(x + 0.02f, y), at(x + 0.09f, y + 0.03f), hex(c.text, 0.45f), 1.f);
                    dl->AddRectFilled(at(x + 0.20f, y - 0.005f), at(x + 0.272f, y + 0.035f), hex(row == 0 ? c.accent : c.text, row == 0 ? 1.f : 0.8f), 1.f);
                    dl->AddLine(at(x + 0.02f, y + 0.075f), at(x + 0.274f, y + 0.075f), hex(c.line), 1.f);
                }
            }
            return;
        }
        for (int i = 0; i < 6; i++) // the sections
            box(0.03f, 0.10f + i * 0.145f, 0.10f, 0.20f + i * 0.145f, i == 1 ? c.chosen : c.panel, i != 1 && style < 2);
        if (style < 2)
        {
            box(0.13f, 0.08f, 0.97f, 0.30f, c.panel, true);
            dl->AddRectFilled(at(0.16f, 0.14f), at(0.32f, 0.20f), hex(c.text), 1.f);
            dl->AddRectFilled(at(0.66f, 0.13f), at(0.76f, 0.25f), hex(c.accent), 1.f);
            dl->AddLine(at(0.80f, 0.22f), at(0.95f, 0.22f), hex(c.accent), U(1.5f));
            for (int row = 0; row < 2; row++)
                for (int i = 0; i < 3; i++)
                {
                    const float x = 0.13f + i * 0.285f, y = row == 0 ? 0.36f : 0.60f, bottom = row == 0 ? 0.55f : 0.92f;
                    box(x, y, x + 0.27f, bottom, c.panel, true);
                    dl->AddRectFilled(at(x, y), at(x + 0.012f, y + 0.07f), hex(c.accent), 0.f);
                    dl->AddRectFilled(at(x + 0.03f, y + 0.10f), at(x + (i == 1 ? 0.18f : 0.22f), y + 0.14f), hex(c.text, 0.55f), 1.f);
                }
        }
        else
        {
            for (int row = 0; row < 3; row++)
                for (int i = 0; i < 3; i++)
                {
                    const float x = 0.13f + i * 0.215f, y = 0.10f + row * 0.28f;
                    box(x, y, x + 0.20f, y + 0.25f, c.panel, false);
                    dl->AddRectFilled(at(x + 0.025f, y + 0.06f), at(x + 0.12f, y + 0.09f), hex(c.text, 0.55f), 1.f);
                    dl->AddRectFilled(at(x + 0.025f, y + 0.14f), at(x + (row == 1 && i == 0 ? 0.17f : 0.15f), y + 0.19f), hex(row == 1 && i < 2 ? c.accent : 0x3A4147), 2.f);
                }
            box(0.79f, 0.10f, 0.97f, 0.91f, c.panel, false);
            dl->AddRectFilled(at(0.815f, 0.17f), at(0.90f, 0.31f), hex(0xFF7A1A), 2.f);
            for (int i = 0; i < 4; i++)
                dl->AddRectFilled(at(0.815f, 0.42f + i * 0.11f), at(0.94f, 0.45f + i * 0.11f), hex(c.text, 0.45f), 1.f);
        }
    };

    // The five styles; one row of them when there is width, three and two otherwise
    const auto StylePanel = [&](ImVec2 p, ImVec2 q)
    {
        const float top = InfoPanel(p, q, Lx("Style", "Estilo", "Estilo", "Стиль"));
        const char* names[] = { "Industrial", "Clean Olive", Lx("Modern green", "Moderno verde", "Moderno verde", "Современный зелёный"), Lx("Modern blue", "Moderno azul", "Moderno azul", "Современный синий"),
                                Lx("White and orange", "Blanco y naranja", "Branco e laranja", "Бело-оранжевый") };
        const int now_ = UiStyleIndex(config), columns = q.x - p.x > 900.f ? 5 : 3, rows = columns == 5 ? 1 : 2;
        const float pad = design != 0 ? 24.f : 15.f, gap = 16.f, h = (q.y - 12.f - top - 12.f - 10.f * (rows - 1)) / rows;
        for (int i = 0; i < 5; i++)
        {
            // All of one size; three over two: the two in the middle of their row
            const int inRow = i / columns == rows - 1 ? 5 - columns * (rows - 1) : columns;
            const float w = (q.x - p.x - pad * 2.f - gap * (columns - 1)) / columns;
            const float x = p.x + pad + (columns - inRow) * (w + gap) * 0.5f + (i % columns) * (w + gap), y = top + 12.f + (i / columns) * (h + 10.f);
            const float picture = h - 28.f;
            At(x, y);
            ImGui::PushID(i);
            const bool pressed = ImGui::InvisibleButton("##style", Sz(w, h));
            const bool over = ImGui::IsItemHovered();
            ImGui::PopID();
            // The picture as wide as its place: the drawing stretches, it is a sketch
            StylePicture(ImVec2(x, y), ImVec2(x + w, y + picture), i);
            dl->AddRect(P(x, y), P(x + w, y + picture), Col(i == now_ ? IlionTheme::Chosen() : over ? pal::Text2 : pal::Line), U(8.f), 0, U(i == now_ ? 2.5f : 1.f));
            Text(fBold, 18.f, ImVec2(x + 2.f, y + picture + 6.f), i == now_ ? IlionTheme::Chosen() : over ? pal::Text : pal::Text2, names[i]);
            if (i == now_)
                LampAt(x + w - 12.f, y + picture + 16.f, IlionTheme::PilotOn);
            if (pressed && i != now_)
                ChooseUiStyle(config, i);
        }
    };

    // What was changed from the menu since the game started, each with its way back
    const auto ChangesPanel = [&](ImVec2 p, ImVec2 q)
    {
        auto& list = IlionChanges::changes;
        const int unsaved = (int) std::count_if(list.begin(), list.end(), [](const auto& c) { return !c.saved; });
        const std::string note = unsaved > 0 ? StrFmt(Lx("%d not saved", "%d sin guardar", "%d sem salvar", "не сохранено: %d"), unsaved) : std::string();
        const float top = InfoPanel(p, q, Lx("Latest changes", "Últimos cambios", "Últimas mudanças", "Последние изменения"), note.empty() || (framed && q.y - p.y < 230.f) ? nullptr : note.c_str());
        if (list.empty())
        {
            const float middle = (top + q.y) * 0.5f;
            fitCentred(fUi, framed ? 16.f : 21.f, 13.f, ImVec2(p.x + 24, middle - 28), ImVec2(q.x - 24, middle), pal::Text2,
                       Lx("What you change in the menu appears here", "Aquí sale lo que vayas cambiando en el menú", "Aqui aparece o que você mudar no menu", "Здесь появится всё, что вы измените"));
            fitCentred(fUi, framed ? 16.f : 21.f, 13.f, ImVec2(p.x + 24, middle), ImVec2(q.x - 24, middle + 28), pal::Text2,
                       Lx("so you can undo it", "para que puedas deshacerlo", "para você poder desfazer", "и это можно отменить"));
            return;
        }
        std::function<void()> undo;
        const bool flat = framed && q.y - p.y < 230.f; // a low box (Compact): its key goes up beside the name, the rows take the rest
        const bool narrow = flat || q.x - p.x < 600.f;
        const float edge = narrow ? 15.f : 24.f, foot_ = flat ? 4.f : narrow ? 48.f : 58.f, each = (q.y - foot_ - 4.f - top) / 4.f;
        if (flat && !note.empty())
            Text(fUi, 15.f, ImVec2(q.x - 200.f - Measure(fUi, 15.f, note.c_str()).x, p.y + 11.f), pal::Yellow, note.c_str());
        const float key = flat ? (std::min)(24.f, each - 6.f) : narrow ? 26.f : 34.f;
        for (int i = 0; i < (int) list.size() && i < 4; i++)
        {
            const auto& change = list[i];
            const float y = top + 2.f + each * i, middle = y + each * 0.5f, keyW_ = narrow ? 36.f : 46.f;
            const float names_ = flat ? 200.f : narrow ? 124.f : 178.f, left = p.x + edge + names_, right = q.x - edge - keyW_ - 12.f;
            const float size = IlionTheme::Tiles::FitSize(fBold, U(narrow ? 17.f : 20.f), U(13.f), U(names_ - 8.f) / IlionTheme::letter, change.name.c_str()) / U(1.f);
            Text(fBold, size, ImVec2(p.x + edge, middle - size * 0.5f), pal::Text, change.name.c_str());
            // Before, an arrow, now
            const float room = (right - left - 34.f) * 0.5f;
            const auto word = [&](float x, const std::string& text, const ImVec4& tone)
            {
                std::string shown_ = text;
                const float s = IlionTheme::Tiles::FitSize(fUi, U(narrow ? 16.f : 19.f), U(13.f), U(room) / IlionTheme::letter, text.c_str()) / U(1.f);
                dl->PushClipRect(P(x, y), P(x + room, y + each), true);
                Text(fUi, s, ImVec2(x, middle - s * 0.5f), tone, shown_.c_str());
                dl->PopClipRect();
            };
            word(left, change.from, pal::Text2);
            const float arrow = left + room + 8.f;
            dl->AddLine(P(arrow, middle), P(arrow + 12.f, middle), Col(pal::Dim), U(2.f));
            dl->AddTriangleFilled(P(arrow + 10.f, middle - 5.f), P(arrow + 10.f, middle + 5.f), P(arrow + 18.f, middle), Col(pal::Dim));
            word(left + room + 34.f, change.to, change.saved ? pal::Text : pal::Yellow);
            At(q.x - edge - keyW_, middle - key * 0.5f);
            ImGui::PushID(i);
            if (Button("##undoChange", "", ImVec2(keyW_, key), false, pal::Green, 18.f))
                undo = change.undo;
            ImGui::PopID();
            BackArrow(q.x - edge - keyW_ * 0.5f, middle, flat ? 5.5f : 7.5f, pal::Green);
            if (i > 0)
                dl->AddLine(P(p.x + edge, y), P(q.x - edge, y), Col(pal::Line), 1.f);
        }
        const float wholeW = flat ? 170.f : q.x - p.x - edge * 2.f;
        At(q.x - edge - wholeW, flat ? p.y + 5.f : q.y - foot_ + 4.f);
        const std::string whole = list.size() > 4 ? StrFmt(Lx("Undo all (%d)", "Deshacer todo (%d)", "Desfazer tudo (%d)", "Отменить всё (%d)"), (int) list.size()) : std::string(Lx("Undo all", "Deshacer todo", "Desfazer tudo", "Отменить всё"));
        if (Button("##undoAll", whole.c_str(), ImVec2(wholeW, flat ? 26.f : narrow ? 34.f : 40.f), false, pal::Green, flat ? 15.f : 19.f))
            undo = [all = list]()
            {
                for (const auto& change : all)
                    change.undo();
            };
        if (undo)
        {
            undo();
            IlionChanges::Look(_limitFps, _mipBias, currentBackend, true);
        }
    };

    // Two lists: the PC and the game at the left, what is there to use at the right
    const auto StatusTiles = [&]()
    {
        const auto fact = [&](const char* name, const std::string& value, const ImVec4& colour)
        { IlionTheme::Tiles::Fact(name, value.empty() ? "-" : value.c_str(), value.empty() ? pal::Text2 : colour); };
        const auto& gpu = HeaderGpu();
        const auto& mode = state.currentSwapchainDesc.BufferDesc;
        MEMORYSTATUSEX memory { sizeof(MEMORYSTATUSEX) };
        const bool ram = GlobalMemoryStatusEx(&memory) != 0;
        const auto gb = [](double bytes) { return StrFmt("%.0f GB", bytes / 1073741824.0); };
        IlionTheme::Tiles::page.panel = 0;
        fact(Lx("Game", "Juego", "Jogo", "Игра"), !state.gameName.empty() ? state.gameName : state.gameExe, IlionTheme::InfoGold);
        fact("API", ApiName(state.api != NotSelected ? state.api : state.swapchainApi), pal::Text);
        fact("ILION", std::string("v") + BuildInfo::IlionVersion(), IlionTheme::InfoLime);
        fact(Lx("Graphics card", "Tarjeta gráfica", "Placa de vídeo", "Видеокарта"), gpu.name, pal::Text);
        fact("Driver", gpu.driver, pal::Text);
        fact(Lx("Video memory", "Memoria de vídeo", "Memória de vídeo", "Видеопамять"), ctx.primaryGpu->dedicatedVramInBytes > 0 ? gb((double) ctx.primaryGpu->dedicatedVramInBytes) : std::string(), pal::Text);
        fact("RAM", ram ? gb((double) memory.ullTotalPhys) : std::string(), pal::Text);
        fact(Lx("Screen", "Pantalla", "Tela", "Экран"),
             mode.Width == 0 ? std::string() : screenHz > 0 ? StrFmt("%ux%u  %d Hz", mode.Width, mode.Height, screenHz) : StrFmt("%ux%u", mode.Width, mode.Height), IlionTheme::InfoCyan);

        IlionTheme::Tiles::page.panel = 1;
        const auto present = [&](const char* name, bool there, const char* word = nullptr)
        {
            const ImVec4 lamp = there ? IlionTheme::PilotOn : pal::Dim;
            IlionTheme::Tiles::Fact(name, word != nullptr ? word : there ? Lx("Ready", "Disponible", "Disponível", "Готово") : Lx("Not here", "No está", "Ausente", "Нет"),
                                    there ? pal::Text : pal::Text2, &lamp);
        };
        const auto fsr4 = ctx.primaryGpu->fsr4Support;
        present("FSR 4", fsr4 != FSR4Support::None, fsr4 == FSR4Support::None ? Lx("Not on this GPU", "No en esta GPU", "Não nesta GPU", "Не на этой GPU") : IsFsr4Int8(fsr4) ? "INT8" : Lx("Full", "Completo", "Completo", "Полный"));
        present("FSR (FFX)", FfxApiProxy::Dx12Module() != nullptr);
        present("XeSS", state.libxessExists || XeSSProxy::Module() != nullptr);
        present("DLSS", state.NVNGX_DLSS_Path.has_value());
        present("Neural Rendering", DlssNr::Mochi::FilesPresentSeen());
        present("Ray Reconstruction", IlionOpenRr::Get().install.loaded);
        present("ReShade", IlionReShade::Get().moduleFound);
        present("OptiPatcher", state.isOptiPatcherSucceed);
    };

    const auto LogTiles = [&]() { RenderLoggingSettings(ctx); };

    // The two generators outside the game: a column each
    const auto ExternalTiles = [&]()
    {
        auto& page = IlionTheme::Tiles::page;
        for (const char* key : { "Turn AFMF on##Afmf", "Turn AFMF off##Afmf", "Search mode##Afmf", "Performance mode##Afmf", "Fast motion response##Afmf", "Algorithm##Afmf" })
            page.panelOf[key] = 1;
        page.alias["Fast motion response##Afmf"] = Lx("Fast motion", "Movimiento rápido", "Movimento rápido", "Быстрое движение");
        page.alias["Algorithm##Afmf"] = Lx("Algorithm", "Algoritmo", "Algoritmo", "Алгоритм");
        IlionTheme::Tiles::Only({ "Start##ExtFg", "Stop##ExtFg", "Generator##ExtFg", "Multiplier##ExtFg", "Kind of game##ExtFg", "##ExtFgTileLimit",
                                  "Generated frame size (%)##ExtFg", "Turn AFMF on##Afmf", "Turn AFMF off##Afmf", "Search mode##Afmf", "Performance mode##Afmf",
                                  "Fast motion response##Afmf", "Algorithm##Afmf" });
        if (!framed) // the framed page has no row for what can't be used
        externalFgTileSize = [&]()
        {
            const auto only = std::move(page.only);
            page.only.clear();
            IlionTheme::Tiles::Name(Lx("Generated size", "Tamaño generado", "Tamanho gerado", "Размер кадра"));
            TileUnavailable(Lx("With manual size", "Con tamaño manual", "Com tamanho manual", "При ручном размере"));
            page.only = only;
        };
        RenderExternalFgTab(ctx);
        externalFgTileSize = nullptr;
        IlionTheme::Tiles::Only({});
        // What this driver doesn't offer keeps its row, so the two panels go in step
        page.panel = 1;
        const char* rest[] = { Lx("Turned on", "Encendido", "Ligado", "Включено"), Tr("Search mode"), Tr("Performance mode"), Lx("Fast motion", "Movimiento rápido", "Movimento rápido", "Быстрое движение"),
                               Lx("Algorithm", "Algoritmo", "Algoritmo", "Алгоритм") };
        for (int i = page.panels[1].now; i < 5; i++)
        {
            IlionTheme::Tiles::Name(rest[i]);
            TileUnavailable();
        }
        if (!framed) // there it is in its check
        IlionTheme::Tiles::Fact(Lx("AMD's key", "Tecla de AMD", "Tecla da AMD", "Клавиша AMD"), IlionAfmf::ToggleHotkeyText().c_str(), pal::Text);
    };

    const auto CompatTiles = [&]()
    {
        IlionTheme::Tiles::Only({ "##use", "Load ASI plugins", "Disable Splash message", "Check for Update", "Use Precompiled Shaders", "DRS Override Minimum",
                                  "DRS Override Maximum" });
        for (const char* key : { "Disable Splash message", "Check for Update", "DRS Override Minimum", "DRS Override Maximum" })
            IlionTheme::Tiles::page.panelOf[key] = 1;
        RenderUpscalerInputsSettings(ctx);
        RenderAdvancedSettings(ctx);
        IlionTheme::Tiles::Only({});
        // The complete cards of the published interface: only for who asks for them
        IlionTheme::Tiles::page.panel = 1;
        const char* states[] = { IlionTheme::Tiles::offOn[0], IlionTheme::Tiles::offOn[1] };
        const int expert = IlionTheme::Tiles::Choice("##TileExpert", Lx("Expert settings", "Ajustes expertos", "Ajustes avançados", "Экспертные настройки"), states, 2, designExpert ? 1 : 0);
        if (expert >= 0)
        {
            designExpert = expert == 1;
            config->MenuExpert = designExpert;
            config->SaveMenuPreferences();
        }
    };

    // A page of its own geometry between two corners, on the ground of the window
    const auto PlainPage = [&](const char* id, ImVec2 p, ImVec2 q, const auto& draw)
    {
        PushContentStyle();
        ImGui::PushFont(fUi, U(18.f));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
        const bool open = BeginArea(id, p, q);
        ImGui::PopStyleVar();
        if (open)
            draw();
        ImGui::EndChild();
        ImGui::PopFont();
        PopContentStyle();
    };

    // What the colour of a figure means, over the figures of the information panel: the scales they really use
    if (design != 0 && !ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId) && ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows) &&
        (design == 3 ? ImGui::IsMouseHoveringRect(P(x1 - 306.f, 76.f), P(x1, 210.f), false) : ImGui::IsMouseHoveringRect(P(x1 + 20.f, 128.f), P(W - 16.f, 350.f), false)))
    {
        PushContentStyle();
        ImGui::PushFont(fUi, U(18.f));
        if (ImGui::BeginTooltip())
        {
            ImGui::TextUnformatted(Lx("What the colours mean", "Qué significa cada color", "O que cada cor significa", "Что значат цвета"));
            ImGui::Spacing();
            const auto line = [&](const char* name, const std::vector<std::pair<std::string, ImVec4>>& steps)
            {
                ImGui::TextColored(Tone(pal::Text2), "%s", name);
                float x = U(130.f);
                for (const auto& [text, colour] : steps)
                {
                    ImGui::SameLine(x);
                    ImGui::TextColored(Tone(colour), "%s", text.c_str());
                    x += U(96.f);
                }
            };
            const auto levels = [&](const char* unit, int good, int fair, int high, ImVec4 (*tone)(double))
            {
                return std::vector<std::pair<std::string, ImVec4>> { { StrFmt("< %d%s", good, unit), tone(good - 1.0) }, { StrFmt("%d - %d", good, fair), tone(good) },
                                                                     { StrFmt("%d - %d", fair, high), tone(fair) }, { StrFmt("%d%s +", high, unit), tone(high) } };
            };
            std::vector<std::pair<std::string, ImVec4>> fps, times;
            for (const auto& [text, value] : { std::pair { "< 60", 30.0 }, { "60 - 89", 60.0 }, { "90 - 110", 90.0 }, { "111 - 144", 111.0 }, { "145 - 199", 145.0 }, { "200 +", 200.0 } })
                fps.emplace_back(text, IlionTheme::FpsBand(value));
            for (int n = 2; n <= 6; n++)
                times.emplace_back(StrFmt("%dX", n), IlionTheme::MultiplierTone(n));
            line("FPS", fps);
            line("Frame Gen", times);
            line(Lx("Latency", "Latencia", "Latência", "Задержка"), levels(" ms", 25, 40, 60, IlionTheme::LatencyLevel));
            line(Lx("Temperature", "Temperatura", "Temperatura", "Температура"), levels(" °C", 65, 80, 90, IlionTheme::TempLevel));
            ImGui::EndTooltip();
        }
        ImGui::PopFont();
        PopContentStyle();
    }

    // The page of a sub-section; false: it has none and keeps its cards
    const auto SimplePage = [&](const Sub& sub, ImVec2 p, ImVec2 q) -> bool
    {
        const auto is = [&](const char* name) { return strcmp(sub.name[0], name) == 0; };
        if (is("Generation"))
            FrameGenPage(p, q);
        else if (is("Latency & FPS"))
            LatencyPage(p, q);
        else if (is("Image"))
            TilePage("##TilesImage", p, q, ImageTiles, 0, false, { Lx("Colour", "Color", "Cor", "Цвет"), Lx("Detail", "Detalle", "Detalhe", "Детали") });
        else if (is("Neural Rendering"))
            TilePage("##TilesNr", p, q, NeuralTiles, 0, false, { Lx("Engine", "Motor", "Motor", "Движок"), Lx("Image", "Imagen", "Imagem", "Изображение") });
        else if (is("Ray Reconstruction"))
        {
            if (IlionOpenRr::Get().install.loaded)
                TilePage("##TilesRrOn", p, q, RayTiles, 0, false,
                         { "Ray Reconstruction", Lx("Guides of the game", "Guías del juego", "Guias do jogo", "Данные игры"), Lx("Mask", "Máscara", "Máscara", "Маска") });
            else
                TilePage("##TilesRr", p, q, RayTiles);
        }
        else if (is("Comparison"))
            ReShadePage(p, q);
        else if (is("Overlay"))
        {
            IlionTheme::Tiles::weights = { 0.42f, 0.29f, 0.29f };
            TilePage("##TilesOverlay", p, q, OverlayTiles, 0, false,
                     { Lx("Settings", "Ajustes", "Ajustes", "Настройки"), Lx("What it shows", "Qué se ve", "O que mostra", "Что видно"),
                       Lx("Your PC", "Tu equipo", "Seu PC", "Компьютер") });
        }
        else if (is("Appearance and menu"))
        {
            if (design == 3)
            {
                const float column = p.x + (q.x - p.x - 16.f) * 0.62f, middle = q.y - 262.f;
                TilePage("##TilesMenu", p, ImVec2(column, middle - 16.f), MenuTiles, 0, false, { Lx("Menu", "Menú", "Menu", "Меню"), Lx("Keys", "Teclas", "Teclas", "Клавиши") });
                ChangesPanel(ImVec2(column + 16.f, p.y), ImVec2(q.x, middle - 16.f));
                StylePanel(ImVec2(p.x, middle), q);
                return true;
            }
            const float split = q.y - 372.f;
            TilePage("##TilesMenu", p, ImVec2(q.x, split - 16.f), MenuTiles, 0, false, { Lx("Menu", "Menú", "Menu", "Меню"), Lx("Keys", "Teclas", "Teclas", "Клавиши") });
            const float half = p.x + (q.x - p.x - 16.f) * 0.5f;
            StylePanel(ImVec2(p.x, split), ImVec2(half, q.y));
            ChangesPanel(ImVec2(half + 16.f, split), q);
        }
        else if (is("Status"))
            TilePage("##TilesStatus", p, q, StatusTiles, 0, false,
                     { Lx("Your PC", "Tu equipo", "Seu PC", "Компьютер"), Lx("Technologies", "Tecnologías", "Tecnologias", "Технологии") });
        else if (is("External FG"))
            TilePage("##TilesExternal", p, q, ExternalTiles, 0, false, { "MFG Super Motion", "AMD AFMF" });
        else if (is("Compatibility"))
            TilePage("##TilesCompat", p, q, CompatTiles, 0, false, { Lx("Game inputs", "Entradas del juego", "Entradas do jogo", "Входы игры"), Lx("General", "General", "Geral", "Общее") });
        else if (is("Benchmark"))
            PlainPage("##PageBenchmark", p, q, [&]() { RenderBenchmark(ctx); });
        else if (is("Profiles"))
        {
            IlionCommunityUi::profileTiles = true;
            PlainPage("##PageProfiles", p, q, [&]() { RenderProfilesTab(ctx); });
            IlionCommunityUi::profileTiles = false;
        }
        else if (is("Community"))
        {
            PushContentStyle();
            ImGui::PushFont(fUi, U(19.f));
            if (BeginArea("##PageCommunity", p, q))
                RenderCommunityPanel(ctx);
            ImGui::EndChild();
            ImGui::PopFont();
            PopContentStyle();
        }
        else if (is("Log"))
            TilePage("##TilesLog", p, q, LogTiles);
        else
            return false;
        return true;
    };
    const auto HasSimplePage = [&](const Sub& sub) { return sub.section != 9; }; // Community has one presentation
