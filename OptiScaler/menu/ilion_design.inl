// ILION designs: navigation, header, tabs, footer and the one information panel of the two new designs (1 green,
// 2 blue): the same places, sizes and letter in their own colours. Included inside RenderIlionShell: it uses its state, and the pages under it stay the ones of
// the published interface. Every figure is one ILION measures; what isn't measured shows "-", never an estimate.

    ImFont* const fBold = fUi;

    // Text centred in a box, smaller when it doesn't fit, cut only as the last resort
    const auto fitCentred = [&](ImFont* f, float size, float minimum, ImVec2 p, ImVec2 q, const ImVec4& colour, const char* text)
    {
        while (size > minimum && Measure(f, size, text).x > q.x - p.x - 10)
            size -= 0.5f;
        const ImVec2 t = Measure(f, size, text);
        dl->PushClipRect(P(p), P(q), true);
        Text(f, size, ImVec2((std::max)(p.x + 4, (p.x + q.x - t.x) * 0.5f), (p.y + q.y - t.y) * 0.5f), colour, text);
        dl->PopClipRect();
    };

    // A tab: a key, or in the white style a word over a line, the open one marked in orange
    const auto TabKey = [&](const char* id, const char* name, ImVec2 size, bool on)
    {
        if (design != 3)
            return Button(id, name, size, on, pal::Green, 20.f);
        const ImVec2 p = Q(ImGui::GetCursorScreenPos());
        const bool pressed = ImGui::InvisibleButton(id, Sz(size.x, size.y));
        const bool hov = ImGui::IsItemHovered();
        fitCentred(fUi, 21.f, 13.f, p, ImVec2(p.x + size.x, p.y + size.y - 4), on || hov ? pal::Text : pal::Text2, name);
        dl->AddRectFilled(P(p.x, p.y + size.y - 3.f), P(p.x + size.x, p.y + size.y - (on ? 0.f : 1.8f)), Col(on ? pal::Green : hov ? pal::Text2 : pal::Dim));
        return pressed;
    };

    static bool designExpert = config->MenuExpert.value_or_default(); // Expert settings: each section gets a last tab with its complete cards
    static bool designAdvanced[kSectionCount] = {}; // the complete cards of a section, behind its last tab

    if (!designExpert)
        std::fill(std::begin(designAdvanced), std::end(designAdvanced), false);

    // The tabs of a section: the same size in every section, the same gap, the name centred; its short form when the
    // whole one doesn't fit
    const auto DesignTabs = [&](const int* shown, int count, ImVec2 at, bool advanced, const char* only = nullptr)
    {
        constexpr float gap = 16.f, height = 46.f;
        const int all = count + (advanced ? 1 : 0);
        const float tabWidth = (x1 - x0 - gap * (all - 1)) / all; // from edge to edge, as the blocks under them
        const auto brief = [&](const char* name) -> const char*
        {
            if (Measure(fUi, 17.f, name).x <= tabWidth - 20)
                return name;
            static const char* const table[][2] = {
                { "Appearance and menu", "Appearance" }, { "Apariencia y menú", "Apariencia" }, { "Aparência e menu", "Aparência" },
                { "Внешний вид и меню", "Внешний вид" }, { "Tarjetas ancladas", "Ancladas" }, { "Cartões fixados", "Fixados" },
                { "Закреплённые карточки", "Карточки" }, { "Ray Reconstruction", "Ray Reconst." }, { "Neural Rendering", "Neural Rend." },
            };
            for (const auto& row : table)
                if (strcmp(row[0], name) == 0)
                    return row[1];
            return name;
        };
        const auto nameOf = [&](int k) -> const char*
        {
            if (only != nullptr)
                return only;
            if (k == subCompare && !designAdvanced[section])
                return "ReShade";
            return brief(subs[k].name[li]);
        };
        for (int n = 0; n < count; n++)
        {
            const int k = only != nullptr ? 0 : shown[n];
            At(at.x + n * (tabWidth + gap), at.y);
            ImGui::PushID(k);
            const bool alone = count == 1; // its tab and Advanced are the two sides of the section
            const bool on = alone ? !(advanced && designAdvanced[section]) : subTab[section] == k && (design != 3 || !designAdvanced[section]);
            if (TabKey("##sub", nameOf(k), ImVec2(tabWidth, height), on))
            {
                if (alone || subTab[section] == k) // the one shown: back to its simple page
                    designAdvanced[section] = false;
                if (only == nullptr)
                    subTab[section] = k;
            }
            ImGui::PopID();
        }
        if (!advanced)
            return;
        At(at.x + count * (tabWidth + gap), at.y);
        if (TabKey("##DesignAdvanced", Lx("Expert", "Experto", "Avançado", "Эксперт"), ImVec2(tabWidth, height), designAdvanced[section]))
            designAdvanced[section] = !designAdvanced[section];
    };

    // Footer: three keys of the same size, in the columns of the blocks
    const auto DesignFooter = [&](ImVec2, ImVec2 ib)
    {
        if (design == 3)
            return; // its keys are at the top, and its foot has the machine
        constexpr float keyH = 46.f, gap = 16.f;
        const float keyW = (x1 - x0 - gap * 2) / 3.f, y = ib.y - keyH;
        At(x0, y);
        if (Button("##ShellWiki", "Wiki", ImVec2(keyW, keyH)))
            ImGui::GetPlatformIO().Platform_OpenInShellFn(ImGui::GetCurrentContext(), "https://github.com/optiscaler/OptiScaler/wiki");
        At(x0 + keyW + gap, y);
        if (Button("##ShellClose", Tr("Close"), ImVec2(keyW, keyH)))
            CloseMainMenu(io);
        At(x0 + (keyW + gap) * 2, y);
        if (Button("##ShellSave", Lx("Save", "Guardar", "Salvar", "Сохранить"), ImVec2(keyW, keyH), true))
            SaveSettingsNow();
        DrawSaveFlash();
    };

    if (design != 0)
    {
        static const char* const navName[kSectionCount][4] = {
            { "Home", "Inicio", "Início", "Главная" },
            { "Upscaling", "Escalado", "Escala", "Масштаб" },
            { "Frame Gen", "Frame Gen", "Frame Gen", "Frame Gen" },
            { "Latency", "Latencia", "Latência", "Задержка" },
            { "Image", "Mejoras", "Melhorias", "Графика" },
            { "Overlay", "Overlay", "Overlay", "Оверлей" },
            { "Personal", "Personal", "Pessoal", "Личное" },
            { "Status", "Estado", "Estado", "Статус" },
            { "Profiles", "Perfiles", "Perfis", "Профили" },
            { "Community", "Comunidad", "Comunidade", "Сообщество" },
            { "GPU Tuning", "Ajuste GPU", "Ajuste GPU", "Тюнинг GPU" },
        };
        const std::string version = std::string("v") + BuildInfo::IlionVersion();
        const auto pick = [&](int i, ImVec2 p, ImVec2 q)
        {
            At(p.x, p.y);
            ImGui::PushID(i);
            if (ImGui::InvisibleButton("nav", Sz(q.x - p.x, q.y - p.y)))
            {
                if (gpuTuningShown && i == kGpuTuningSection && section != i)
                    beforeGpuTuning = section;
                section = i;
            }
            const bool hov = ImGui::IsItemHovered();
            ImGui::PopID();
            return hov;
        };

        if (design == 3)
        {
            advisorUpdate();
            advisorDiagnosis();
#include "ilion_white.inl"
        }
        else
        {
        // Where you are has a colour nothing else in the menu uses: gold over the green design, green over the blue one
        const ImVec4 here = design == 1 ? ImVec4(1.00f, 0.80f, 0.24f, 1.f) : ImVec4(0.45f, 0.90f, 0.48f, 1.f);

        // Navigation ---------------------------------------------------------------------------------------------
        {
            // Tiles, the technologies in one block and the tools in another
            fitCentred(fBold, 30.f, 20.f, ImVec2(16, 14), ImVec2(132, 48), IlionTheme::InfoLime, "ILION");
            fitCentred(fUi, 16.f, 11.f, ImVec2(16, 47), ImVec2(132, 67), pal::Yellow, version.c_str());
            static const int blocks[2][6] = { { 0, 1, 2, 3, 4, -1 }, { kProfilesSection, kCommunitySection, 5, 6, 7, kGpuTuningSection } };
            constexpr float itemH = 74.f, itemGap = 4.f, pad = 6.f;
            float y = 76.f;
            for (const auto& block : blocks)
            {
                int n = 0;
                for (const int i : block)
                    n += i >= 0 && sectionShown(i) ? 1 : 0;
                const float h = pad * 2 + n * itemH + (n - 1) * itemGap;
                dl->AddRectFilled(P(16, y), P(132, y + h), Col(pal::Panel), IlionTheme::shellCardRound);
                float iy = y + pad;
                for (const int i : block)
                {
                    if (i < 0 || !sectionShown(i))
                        continue;
                    const ImVec2 p(16 + pad, iy), q(132 - pad, iy + itemH);
                    const bool hov = pick(i, p, q), sel = section == i;
                    if (sel || hov)
                        dl->AddRectFilled(P(p), P(q), Col(sel ? here : pal::Field), IlionTheme::shellRound);
                    const ImVec4 tone = sel ? IlionTheme::OnAccent : pal::Text;
                    Icon(IconOf(i), ImVec2((p.x + q.x) * 0.5f, p.y + 26), 27.f, Col(tone, sel ? 1.f : 0.9f));
                    fitCentred(fUi, 19.f, 13.f, ImVec2(p.x - 4, p.y + 44), ImVec2(q.x + 4, q.y - 5), tone, navName[i][li]);
                    if (sectionLed[i] != Led::Off)
                        dl->AddCircleFilled(P(q.x - 14, p.y + 13), U(4.f), Col(sel ? IlionTheme::OnAccent : LedColor(sectionLed[i])));
                    iy += itemH + itemGap;
                }
                y += h + 12;
            }
        }
        {
            const char* fork = "OptiScaler Fork";
            constexpr float navRight = 148.f;
            Text(fUi, 12.f, ImVec2((navRight - Measure(fUi, 12.f, fork).x) * 0.5f, H - 39), pal::Dim, fork);
        }

        // Header: the page, and at the right TOCHKA, SPUTNIK, the design and the language ------------------------
        {
            constexpr float langW = 210.f, keyH = 40.f, gap = 10.f, keyW = 96.f;
            const float yk = 22.f;
            const float langX = x1 - langW, designX = langX - gap - keyW, sputnikX = designX - gap - keyW;

            At(sputnikX, yk);
            if (Button("##SputnikKey", "Sputnik", ImVec2(keyW, keyH), false, pal::Green, 18.f))
            {
                config->MenuUiPresentation = std::string("sputnik");
                config->SaveMenuPreferences();
            }
            At(designX, yk);
            if (Button("##StyleKey", Lx("Style", "Estilo", "Estilo", "Стиль"), ImVec2(keyW, keyH), false, pal::Green, 18.f))
                section = 6; // Personal has the styles
            if (ImGui::IsItemHovered())
            {
                ImGui::PushFont(fUi, U(16.f));
                WrappedTooltip("%s", Lx("Choose how the menu looks: Industrial, Clean Olive or Modern.", "Elige cómo se ve el menú: Industrial, Clean Olive o Moderno.",
                                        "Escolha como o menu aparece: Industrial, Clean Olive ou Moderno.", "Выберите вид меню: Industrial, Clean Olive или современный."));
                ImGui::PopFont();
            }

            const char* title = kSections[section].name[li];
            const float titleW = Measure(fBold, 34.f, title).x;
            const float tochkaLeft = TochkaLink(x0 + (std::max)(titleW, 340.f) + 16, sputnikX - 12, yk + keyH * 0.5f, 46, 18.f, pal::Text2, pal::Text);
            const bool notices = state.nvngxIniDetected || (ctx.versionStatus.completed && ctx.versionStatus.updateAvailable && !ctx.versionStatus.latestTag.empty());
            Text(fBold, notices ? 28.f : 34.f, ImVec2(x0 + 2, notices ? 12.f : 24.f), pal::Text, section == kGpuTuningSection ? navName[section][li] : title);

            PushContentStyle();
            ImGui::PushFont(fUi, U(15.f));
            if (notices)
            {
                // A notice of the published header takes the place of the page's description
                if (BeginArea("##ShellNotices", ImVec2(x0, 50), ImVec2(tochkaLeft - 12, 90)))
                    RenderMainMenuHeaderMessages(ctx);
                ImGui::EndChild();
            }
            if (BeginArea("##ShellLanguage", ImVec2(langX, yk), ImVec2(x1, yk + 50)))
            {
                PushComboStyle();
                ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, Sz(12.f, 11.f));
                RenderLanguageSelector(config);
                ImGui::PopStyleVar();
                PopComboStyle();
            }
            ImGui::EndChild();
            ImGui::PopFont();
            PopContentStyle();
            designTop = 92.f;
        }

        advisorUpdate();
        advisorDiagnosis();

        // The information panel: the only place with figures -----------------------------------------------------
        {
            const float mx0 = W - 328, mx1 = W - 16, px = mx0 + 20, pr = mx1 - 20;
            const auto block = [&](float top, float bottom)
            { dl->AddRectFilled(P(mx0, top), P(mx1, bottom), Col(pal::Panel), IlionTheme::shellCardRound); };
            const auto rightText = [&](ImFont* f, float size, float y, const ImVec4& colour, const std::string& text)
            { Text(f, size, ImVec2(pr - Measure(f, size, text.c_str()).x, y), colour, text.c_str()); };
            const auto row = [&](float y, const char* name, const std::string& value, const ImVec4& colour)
            {
                Text(fUi, 18.f, ImVec2(px, y), pal::Text2, name);
                const float room = pr - px - Measure(fUi, 18.f, name).x - 12;
                float size = 18.f;
                while (size > 12.f && Measure(fBold, size, value.c_str()).x > room)
                    size -= 0.5f;
                rightText(fBold, size, y + (18.f - size) * 0.6f, colour, value);
            };
            // A row of several figures, each one in its colour
            const auto figures = [&](float y, const char* name, const std::vector<std::pair<std::string, ImVec4>>& parts)
            {
                Text(fUi, 18.f, ImVec2(px, y), pal::Text2, name);
                const float room = pr - px - Measure(fUi, 18.f, name).x - 10, space = 10.f;
                float size = 18.f, width = 0.f;
                const auto whole = [&]()
                {
                    width = space * (parts.size() - 1);
                    for (const auto& part : parts)
                        width += Measure(fBold, size, part.first.c_str()).x;
                    return width;
                };
                while (whole() > room && size > 12.f)
                    size -= 0.5f;
                float x = pr - width;
                for (const auto& [text, colour] : parts)
                {
                    Text(fBold, size, ImVec2(x, y + (18.f - size) * 0.6f), colour, text.c_str());
                    x += Measure(fBold, size, text.c_str()).x + space;
                }
            };
            const std::string none = "-";

            const auto fgNow = IlionDynamicMfg::Get();
            const bool generating = fgNow.multiplier > 1 && !fgNow.backendError &&
                                    (fgNow.gen == IlionDynamicMfg::Gen::Confirmed || fgNow.gen == IlionDynamicMfg::Gen::Detected);
            const double ft = std::isfinite(ctx.frameTime) && ctx.frameTime > 0.0 ? ctx.frameTime : 0.0;
            // As SPUTNIK's bar: ILION's own FG with what was counted going out, else the presents
            const double total = generating && fgNow.own ? (fgNow.finalMeasured ? (double) fgNow.finalFps : 0.0) : ft > 0.0 ? 1000.0 / ft : 0.0;
            const double base = generating ? (fgNow.baseMeasured ? (double) fgNow.baseFps : 0.0) : total;

            // The game and what it runs on
            float y = 16.f;
            {
                block(y, y + 100);
                const std::string game = !state.gameName.empty() ? state.gameName : state.gameExe;
                float size = 25.f;
                while (size > 15.f && Measure(fBold, size, game.c_str()).x > pr - px)
                    size -= 0.5f;
                dl->PushClipRect(P(px, y), P(pr, y + 100), true);
                Text(fBold, size, ImVec2(px, y + 10), IlionTheme::InfoGold, game.empty() ? "-" : game.c_str());
                std::string api = ApiName(state.api != NotSelected ? state.api : state.swapchainApi);
                if (IdentifyGpu::gameUsesDxvk())
                    api += " (DXVK)";
                else if (IdentifyGpu::gameUsesVkd3dProton())
                    api += " (VKD3D)";
                const auto& gpuHeader = HeaderGpu();
                Text(fUi, 17.f, ImVec2(px, y + 46), pal::Text, (gpuHeader.name + "  ·  " + api).c_str());
                if (!gpuHeader.driver.empty())
                    Text(fUi, 17.f, ImVec2(px, y + 69), pal::Text2, (std::string(Lx("Driver ", "Driver ", "Driver ", "Драйвер ")) + gpuHeader.driver).c_str());
                dl->PopClipRect();
                y += 110;
            }

            // Frames: what reaches the screen, what the game renders and what is generated
            {
                block(y, y + 222);
                Text(fBold, 92.f, ImVec2(px - 4, y + 20), total > 0.0 ? IlionTheme::FpsBand(total) : pal::Text2, total > 0.0 ? StrFmt("%.0f", total).c_str() : "-");

                Text(fBold, 22.f, ImVec2(px + Measure(fBold, 92.f, total > 0.0 ? StrFmt("%.0f", total).c_str() : "-").x + 6, y + 80), pal::Text2, "FPS");

                // The scale of colours, with a mark for the base and a longer one for the total
                const double limits[] = { 0, 60, 90, 111, 145, 200, 240 };
                const float sy = y + 130;
                const auto sx = [&](double fps) { return px + (pr - px) * (float) (std::clamp(fps, 0.0, 240.0) / 240.0); };
                for (int i = 0; i < 6; i++)
                {
                    dl->AddRectFilled(P(sx(limits[i]) + 1, sy), P(sx(limits[i + 1]) - 1, sy + 6), Col(IlionTheme::FpsBand(limits[i] + 1), 0.85f), U(3.f));
                    if (i > 0)
                    {
                        const std::string mark = StrFmt("%.0f", limits[i]);
                        Text(fUi, 16.f, ImVec2(sx(limits[i]) - Measure(fUi, 16.f, mark.c_str()).x * 0.5f, sy + 12), pal::Text2, mark.c_str());
                    }
                }
                const auto needle = [&](double fps, float reach)
                {
                    const float x = sx(fps);
                    dl->AddRectFilled(P(x - 3, sy - reach - 1), P(x + 3, sy + 7 + reach), Col(pal::Panel), U(2.f));
                    dl->AddRectFilled(P(x - 1.5f, sy - reach), P(x + 1.5f, sy + 6 + reach), Col(pal::Text), U(1.f));
                };
                if (generating && base > 0.0)
                    needle(base, 2.f);
                if (total > 0.0)
                    needle(total, 7.f);

                const float third = (pr - px) / 3.f;
                const auto figure = [&](int n, const char* name, const std::string& value, const ImVec4& colour)
                {
                    const float x = px + third * n;
                    Text(fUi, 17.f, ImVec2(x, y + 164), pal::Text2, name);
                    Text(fBold, 27.f, ImVec2(x, y + 184), colour, value.c_str());
                };
                figure(0, "Base", base > 0.0 ? StrFmt("%.0f", base) : none, base > 0.0 ? IlionTheme::FpsBand(base) : pal::Text2);
                const bool both = generating && base > 0.0 && total >= base;
                figure(1, Lx("Generated", "Generados", "Gerados", "Генер."), generating ? (both ? StrFmt("%.0f", total - base) : none) : std::string("0"),
                       both ? pal::Text : pal::Text2);
                // Counted, or nothing: the one asked for is in the page
                const std::string times = generating ? IlionDynamicMfg::TimesX(fgNow) : std::string("-");
                figure(2, "Frame Gen", times, fgNow.ratioX100 > 0 && generating ? IlionTheme::MultiplierTone(fgNow.multiplier) : pal::Text2);
                y += 232;
            }

            // Frame time: every present of the last seconds, each part in the colour of its rate
            {
                constexpr float h = 128.f;
                block(y, y + h);
                // ORBITA's clock times every frame it sends: they aren't the base ones
                const bool ownFg = generating && fgNow.own && !FlipMeterFG_Dx12::OwnGenerator();
                Text(fUi, 18.f, ImVec2(px, y + 10), pal::Text2, ownFg ? Lx("Frame time (base)", "Tiempo de fotograma (base)", "Tempo de quadro (base)", "Время кадра (база)")
                                                                     : Lx("Frame time", "Tiempo de fotograma", "Tempo de quadro", "Время кадра"));
                rightText(fBold, 20.f, y + 8, ft > 0.0 ? IlionTheme::FpsBand(1000.0 / ft) : pal::Text2, ft > 0.0 ? StrFmt("%.1f ms", ft) : none);

                static std::vector<double> line;
                line.clear();
                for (const double t : state.frameTimes)
                    if (t > 0.0)
                        line.push_back(t);
                const ImVec2 ga(px + 30, y + 44), gb(pr, y + h - 14);
                const double peak = line.empty() ? 0.0 : *std::max_element(line.begin(), line.end());
                const double wanted = (std::max)(ft * 2.0, (std::min)(peak * 1.1, ft * 5.0));
                double step = 1.0;
                for (const double s : { 1.0, 2.0, 5.0, 10.0, 20.0, 50.0, 100.0, 250.0, 1000.0 })
                {
                    step = s;
                    if (s * 4.0 >= wanted)
                        break;
                }
                const double top = (std::max)(step * 2.0, std::ceil(wanted / step) * step);
                const auto gy = [&](double v) { return gb.y - (gb.y - ga.y) * (float) (std::clamp(v, 0.0, top) / top); };
                for (double v = 0.0; v <= top + 0.001; v += step)
                {
                    dl->AddLine(P(ga.x, gy(v)), P(gb.x, gy(v)), Col(pal::Line), 1.f);
                    const std::string mark = StrFmt("%.0f", v);
                    Text(fUi, 15.f, ImVec2(ga.x - 7 - Measure(fUi, 15.f, mark.c_str()).x, gy(v) - 9), pal::Text2, mark.c_str());
                }
                for (size_t i = 1; i < line.size(); i++)
                {
                    const auto gx = [&](size_t k) { return ga.x + (gb.x - ga.x) * k / (float) (line.size() - 1); };
                    dl->AddLine(P(gx(i - 1), gy(line[i - 1])), P(gx(i), gy(line[i])), Col(IlionTheme::FpsBand(1000.0 / line[i])), U(1.6f));
                }
                y += h + 10;

                // 1% low, as the overlay counts it: the slowest hundredth of the frame times kept, twice a second
                static double low1 = 0.0;
                static uint64_t lowTick = 0;
                if (GetTickCount64() - lowTick > 500)
                {
                    lowTick = GetTickCount64();
                    low1 = 0.0;
                    if (line.size() >= 100)
                    {
                        const size_t worst = line.size() / 100;
                        std::partial_sort(line.begin(), line.begin() + worst, line.end(), std::greater<double>());
                        double sum = 0.0;
                        for (size_t i = 0; i < worst; i++)
                            sum += line[i];
                        low1 = 1000.0 / (sum / (double) worst);
                    }
                }

                // Resolution, the upscaler and its time, the generator, latency and 1% low
                block(y, y + 140);
                // Who upscales: ILION's upscaler, or OpenRR's Ray Reconstruction, which does it itself (its log says the
                // resolutions and the time of its network)
                const auto rr = IlionOpenRr::Get();
                const bool rrOn = rr.install.loaded && IlionOpenRr::RrRunning(rr.telemetry);
                const bool ownUpscaler = upscalerOn && feature->RenderWidth() > 0;
                const bool rrUpscaler = !ownUpscaler && rrOn && rr.telemetry.renderW > 0;
                const bool upscaling = ownUpscaler || rrUpscaler;
                const unsigned inW = ownUpscaler ? feature->RenderWidth() : rr.telemetry.renderW;
                const unsigned inH = ownUpscaler ? feature->RenderHeight() : rr.telemetry.renderH;
                const unsigned outW = ownUpscaler ? feature->TargetWidth() : rrUpscaler ? rr.telemetry.outputW : state.currentSwapchainDesc.BufferDesc.Width;
                const unsigned outH = ownUpscaler ? feature->TargetHeight() : rrUpscaler ? rr.telemetry.outputH : state.currentSwapchainDesc.BufferDesc.Height;
                float x = px;
                const auto piece = [&](const std::string& text, const ImVec4& colour, float size)
                {
                    Text(fBold, size, ImVec2(x, y + 12), colour, text.c_str());
                    x += Measure(fBold, size, text.c_str()).x;
                };
                const std::string out = outW > 0 ? StrFmt("%ux%u", outW, outH) : none;
                if (upscaling)
                {
                    const std::string in = StrFmt("%ux%u", inW, inH);
                    float size = 22.f;
                    while (size > 14.f && Measure(fBold, size, (in + "  >  " + out).c_str()).x > pr - px)
                        size -= 0.5f;
                    piece(in, IlionTheme::InfoAmber, size);
                    piece("  >  ", pal::Text, size);
                    piece(out, IlionTheme::InfoCyan, size);
                }
                else
                    piece(out, IlionTheme::InfoCyan, 22.f);

                std::string tech = rrUpscaler ? std::string("Ray Reconstruction") : upscaling ? UpscalerLabel(feature) : std::string(Tr("Off"));
                if (const size_t cut = (std::min)(tech.find(" \xC2\xB7"), tech.find(" (")); cut != std::string::npos)
                    tech.resize(cut);
                double upSum = 0.0;
                int upCount = 0;
                const auto& upTimes = state.upscaleTimes;
                for (size_t k = upTimes.size() > 60 ? upTimes.size() - 60 : 0; k < upTimes.size(); k++)
                    if (upTimes[k] > 0.0)
                    {
                        upSum += upTimes[k];
                        upCount++;
                    }
                const bool timed = rrUpscaler ? rr.telemetry.haveStats : upscaling && upCount > 0 && state.UpscalerTimed();
                const double upMs = !timed ? 0.0 : rrUpscaler ? (double) rr.telemetry.rawLast : upSum / upCount;

                IlionLatency::MenuWants();
                const auto latency = IlionLatency::Get(LatencyReducerId());
                const bool latencyValid = state.swapchainApi == DX12 && latency.valid && latency.system >= 0.0;

                // On or off as the Latency page says it: the output in use, enabled right now
                const bool reducing = InputCommon::low_latency_on() && InputCommon::active_output() != LowLatencyMode::None;
                const char* reducerName = IlionLatency::TechName(InputCommon::active_output());

                row(y + 48, Lx("Upscaler time", "Tiempo del escalador", "Tempo do upscaler", "Время апскейлера"), timed ? StrFmt("%.2f ms", upMs) : none,
                    timed ? IlionTheme::UpscalerLevel(upMs) : pal::Text2);
                row(y + 77, Lx("ILION latency", "Latencia ILION", "Latência ILION", "Задержка ILION"), latencyValid ? StrFmt("%.1f ms", latency.system) : none,
                    latencyValid ? IlionTheme::LatencyLevel(latency.system) : pal::Text2);
                row(y + 106, Lx("1% low", "1 % bajo", "1% baixo", "1% мин."), low1 > 0.0 ? StrFmt("%.0f", low1) : none, low1 > 0.0 ? IlionTheme::FpsBand(low1) : pal::Text2);
                y += 150;

                // The technologies: whether each one is working, the only place of the menu that says it
                block(y, y + 188);
                Text(fBold, 20.f, ImVec2(px, y + 10), pal::Green, Lx("Technologies", "Tecnologías", "Tecnologias", "Технологии"));
                const char* offText = IlionTheme::Tiles::offOn[0];
                const char* restartText = Lx("Restart the game", "Reinicia el juego", "Reinicie o jogo", "Перезапуск");
                float ty = y + 43;
                const auto tech_ = [&](Led led, const char* name, const std::string& value)
                {
                    if (led == Led::Off && value == offText) // off is red; grey is what this game or PC doesn't have
                        led = Led::Red;
                    LedAt(dl, ImVec2(px + 6, ty + 11), 6.f, led);
                    Text(fUi, 18.f, ImVec2(px + 22, ty), pal::Text, name);
                    const float room = pr - px - 22 - Measure(fUi, 18.f, name).x - 10;
                    float size = 18.f;
                    while (size > 11.5f && Measure(fBold, size, value.c_str()).x > room)
                        size -= 0.5f;
                    rightText(fBold, size, ty + (18.f - size) * 0.6f, led == Led::Green ? pal::Text : led == Led::Off ? pal::Text2 : LedColor(led), value);
                    ty += 28;
                };
                const bool upNow = ImGui::GetTime() - lastApplyAt < 6.0 && lastApply != Apply::Hot;
                tech_(upNow ? (lastApply == Apply::Restart ? Led::Orange : Led::Yellow) : upscaling ? Led::Green : Led::Off,
                      Lx("Upscaler", "Escalador", "Upscaler", "Апскейлер"),
                      upNow ? std::string(lastApply == Apply::Restart ? restartText : Lx("Applying...", "Aplicando...", "Aplicando...", "Применяется..."))
                      : upscaling ? tech : std::string(offText));

                const bool fgPending = FgNeedsRestart();
                const bool fgLoaded = fgNow.provider != IlionDynamicMfg::Provider::None && state.swapchainApi != API::DX11;
                tech_(fgNow.backendError || fgNow.notPresented ? Led::Red : generating ? Led::Green : fgPending ? Led::Orange : fgLoaded ? Led::Yellow : Led::Off, "Frame Gen",
                      fgNow.backendError || fgNow.notPresented ? std::string("Error")
                      : generating                             ? std::string(fgNow.name)
                      : fgPending                              ? std::string(restartText)
                      : fgLoaded ? std::string(Lx("Loaded, paused", "Cargado, sin generar", "Carregado, sem gerar", "Загружен, пауза"))
                                 : std::string(offText));
                tech_(reducing ? Led::Green : Led::Off, Lx("Latency", "Latencia", "Latência", "Задержка"),
                      reducing ? std::string(reducerName != nullptr ? reducerName : Tr("On")) : std::string(offText));

                const auto nr = NrSwitchStateNow();
                const bool nrWanted = config->DlssNrEnabled.value_or_default(), nrThere = DlssNr::Mochi::FilesPresentSeen();
                const char* missing = Lx("Not installed", "No instalado", "Não instalado", "Не установлен");
                const char* waiting = Lx("Waiting", "En espera", "Em espera", "Ожидание");
                tech_(nr.active ? Led::Green : nrWanted && nrThere ? (nr.ready ? Led::Yellow : Led::Orange) : Led::Off, "Neural Rendering",
                      nr.active ? IlionTheme::Tiles::offOn[1] : !nrThere ? missing : !nrWanted ? offText : nr.ready ? waiting : restartText);

                const bool rrWanted = rr.install.loaded && IlionOpenRr::GetBool("Enabled", true);
                tech_(rrOn ? Led::Green : rrWanted ? Led::Yellow : Led::Off, "Ray Reconstr.",
                      rrOn ? IlionTheme::Tiles::offOn[1] : !rr.install.loaded ? missing : rrWanted ? waiting : offText);
                y += 198;
            }

            // The machine: HWiNFO or Afterburner, the adapter and Windows
            {
                block(y, H - 27);
                const auto snapshot = HwTelemetry::Get();
                const bool stale = snapshot.polledTick == 0 || GetTickCount64() - snapshot.polledTick > 5000;
                const auto reading = [&](HwTelemetry::Metric metric) -> const HwTelemetry::Value*
                {
                    const auto& v = snapshot.values[metric];
                    return !stale && v.valid ? &v : nullptr;
                };
                using Figures = std::vector<std::pair<std::string, ImVec4>>;
                const auto noSensor = std::string(Lx("no sensor", "sin sensor", "sem sensor", "нет датчика"));
                const auto add = [&](Figures& to, HwTelemetry::Metric metric, const char* format, const auto& colour)
                {
                    if (const auto* v = reading(metric))
                        to.push_back({ StrFmt(format, v->value), colour(v->value) });
                };
                const auto shown = [&](float at, const char* name, Figures parts)
                {
                    if (parts.empty())
                        parts.push_back({ noSensor, pal::Text2 });
                    figures(at, name, parts);
                };
                const auto plain = [&](float) { return pal::Text; };
                const auto load = [&](float) { return IlionTheme::InfoBlue; }; // of the GPU: neither good nor bad
                Figures gpuFigures, hotspot, cpuFigures;
                add(gpuFigures, HwTelemetry::GpuUsage, "%.0f%%", load);
                add(gpuFigures, HwTelemetry::GpuTemp, "%.0f °C", IlionTheme::TempLevel);
                add(gpuFigures, HwTelemetry::GpuPower, "%.0f W", plain);
                add(hotspot, HwTelemetry::GpuHotspot, "%.0f °C", IlionTheme::HotspotLevel);
                add(cpuFigures, HwTelemetry::CpuUsage, "%.0f%%", IlionTheme::LoadLevel);
                add(cpuFigures, HwTelemetry::CpuTemp, "%.0f °C", IlionTheme::TempLevel);
                const auto* used = reading(HwTelemetry::VramUsed);
                const auto* all = reading(HwTelemetry::VramTotal);
                const float usedGb = used != nullptr ? used->value / 1024.0f : 0.0f;
                const ImVec4 vramColour = used == nullptr ? pal::Text2 : IlionTheme::VramLevel(usedGb);

                const MEMORYSTATUSEX& memory = SystemMemory();
                shown(y + 6, "GPU", gpuFigures);
                shown(y + 33, Lx("GPU hotspot", "Hotspot GPU", "Hotspot GPU", "Hotspot GPU"), hotspot);
                shown(y + 60, "CPU", cpuFigures);
                row(y + 87, "VRAM", used != nullptr ? StrFmt("%.1f", usedGb) + (all != nullptr ? StrFmt(" / %.0f GB", all->value / 1024.0f) : std::string(" GB")) : noSensor,
                    vramColour);
                const double usedRam = (double) (memory.ullTotalPhys - memory.ullAvailPhys), allRam = (double) memory.ullTotalPhys;
                row(y + 114, "RAM", allRam <= 0.0 ? none : StrFmt("%.1f / %.0f GB", usedRam / 1073741824.0, allRam / 1073741824.0),
                    allRam <= 0.0 ? pal::Text2 : IlionTheme::LoadLevel(100.0 * usedRam / allRam));
            }
        }
        }
    }
