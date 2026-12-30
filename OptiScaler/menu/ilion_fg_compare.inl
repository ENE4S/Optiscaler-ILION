// ILION 1.5.6: the frame generation comparison (misc/IlionFgCompare.h) inside Benchmark, and its table on the game's
// screen: a dark green screen, amber figures, and Russian letters that spin into each figure when it is measured.
// The figures are only the ones measured; a test that was refused shows why instead of a number.

static const char* CompareText(const char* en, const char* es, const char* pt, const char* ru)
{
    switch (Ilion::CurrentLang())
    {
    case Ilion::Lang::EN:
        return en;
    case Ilion::Lang::PT:
        return pt;
    case Ilion::Lang::RU:
        return ru;
    default:
        return es;
    }
}

static const char* CompareRefusalText(IlionFgCompare::Refusal refusal)
{
    using R = IlionFgCompare::Refusal;
    switch (refusal)
    {
    case R::Counters:
        return CompareText("COUNTERS DISAGREE", "CONTADORES NO COINCIDEN", "CONTADORES DIVERGEM", "СЧЁТЧИКИ РАСХОДЯТСЯ");
    case R::Multiplier:
        return CompareText("MULTIPLIER NOT MET", "NO DA ESE MULTIPLICADOR", "NÃO DÁ O MULTIPLICADOR", "МНОЖИТЕЛЬ НЕ ВЫПОЛНЕН");
    case R::NoFrames:
        return CompareText("NOT ENOUGH FRAMES", "FALTAN FOTOGRAMAS", "FALTAM QUADROS", "МАЛО КАДРОВ");
    case R::Source:
        return CompareText("OTHER COUNTER", "OTRO CONTADOR", "OUTRO CONTADOR", "ДРУГОЙ СЧЁТЧИК");
    default:
        return "";
    }
}

// What the comparison is doing or waits for, one line
static std::string CompareStatus()
{
    using P = IlionFgCompare::Phase;
    const auto& c = IlionFgCompare::comparison;
    const std::string what = c.testing.empty() ? std::string(CompareText("WITHOUT FG", "SIN FG", "SEM FG", "БЕЗ FG")) : c.testing;

    switch (c.phase)
    {
    case P::NeedOff:
        if (c.referenceRefusal != IlionFgCompare::Refusal::None)
            return CompareRefusalText(c.referenceRefusal);
        return CompareText("TURNING FG OFF FOR THE REFERENCE", "APAGANDO EL FG PARA LA REFERENCIA", "DESLIGANDO O FG PARA A REFERÊNCIA",
                           "ОТКЛЮЧЕНИЕ FG ДЛЯ ЭТАЛОНА");
    case P::CloseMenu:
        return CompareText("CLOSE THE MENU AND STAY STILL", "CIERRA EL MENÚ Y QUÉDATE QUIETO", "FECHE O MENU E FIQUE PARADO", "ЗАКРОЙТЕ МЕНЮ И СТОЙТЕ");
    case P::Settling:
        return what + " \xC2\xB7 " + CompareText("STABILISING", "ESTABILIZANDO", "ESTABILIZANDO", "СТАБИЛИЗАЦИЯ") +
               StrFmt(" %d s", (int) std::ceil(std::max(0.0, IlionFgCompare::kSettleMs - c.progressMs) / 1000.0));
    case P::Measuring:
        return what + " \xC2\xB7 " + CompareText("MEASURING", "MIDIENDO", "MEDINDO", "ИЗМЕРЕНИЕ") +
               StrFmt(" %d/%d s", (int) (std::min(c.progressMs, IlionFgCompare::kMeasureMs) / 1000.0), (int) (IlionFgCompare::kMeasureMs / 1000.0));
    case P::Ready:
        if (!c.hasReference)
            return CompareRefusalText(c.referenceRefusal);
        return CompareText("READY: PICK ANOTHER FG AND MEASURE", "LISTO: ELIGE OTRO FG Y PULSA MEDIR", "PRONTO: ESCOLHA OUTRO FG E MEÇA",
                           "ГОТОВО: ВЫБЕРИТЕ ДРУГОЙ FG И ИЗМЕРЬТЕ");
    case P::NotLive:
        return CompareText("THIS FG NEEDS A RESTART: NOT COMPARED", "ESTE FG EXIGE REINICIAR: NO SE COMPARA", "ESTE FG EXIGE REINICIAR: NÃO SE COMPARA",
                           "ЭТОТ FG ТРЕБУЕТ ПЕРЕЗАПУСКА: НЕ СРАВНИВАЕТСЯ");
    case P::Failed:
        return CompareText("THIS FG REPORTS IT ISN'T GENERATING", "ESTE FG AVISA QUE NO ESTÁ GENERANDO", "ESTE FG AVISA QUE NÃO ESTÁ GERANDO",
                           "ЭТОТ FG СООБЩАЕТ, ЧТО НЕ ГЕНЕРИРУЕТ");
    case P::Dynamic:
        return CompareText("SET A FIXED MULTIPLIER", "PON UN MULTIPLICADOR FIJO", "USE UM MULTIPLICADOR FIXO", "ЗАДАЙТЕ ПОСТОЯННЫЙ МНОЖИТЕЛЬ");
    case P::Changed:
        return CompareText("THE SETTINGS CHANGED: MEASURE STARTS A NEW TABLE", "CAMBIARON LOS AJUSTES: MEDIR EMPIEZA OTRA TABLA", "OS AJUSTES MUDARAM: MEDIR COMEÇA OUTRA TABELA",
                           "НАСТРОЙКИ ИЗМЕНИЛИСЬ: ИЗМЕРЕНИЕ НАЧНЁТ НОВУЮ ТАБЛИЦУ");
    default:
        return c.hasReference ? CompareText("FINISHED", "TERMINADO", "TERMINADO", "ЗАВЕРШЕНО") : "";
    }
}

// Warnings about the comparison as a whole, empty when there are none
static std::string CompareWarning()
{
    const auto& c = IlionFgCompare::comparison;
    if (!c.hasReference)
        return "";

    bool limited = c.reference.limited;
    for (const auto& column : c.columns)
        for (const auto& cell : column.cells)
            limited = limited || (cell.measured && cell.figures.limited);
    if (limited)
        return CompareText("AN FPS LIMIT OR V-SYNC IS ON: THE COST ISN'T THE REAL ONE", "HAY LÍMITE DE FPS O V-SYNC: EL COSTE NO ES EL REAL",
                           "HÁ LIMITE DE FPS OU V-SYNC: O CUSTO NÃO É O REAL", "ВКЛЮЧЁН ЛИМИТ FPS ИЛИ V-SYNC: ЦЕНА НЕ НАСТОЯЩАЯ");

    if (c.hasClosing)
    {
        const auto drift = IlionFgCompare::ChangeOf(c.closing.base, c.reference.base);
        if (drift.valid && std::fabs(drift.percent) > std::max(3.0, drift.margin))
            return StrFmt(CompareText("THE SCENE CHANGED %+.0f %% WITHOUT FG: REPEAT IT", "LA ESCENA CAMBIÓ %+.0f %% SIN FG: REPÍTELA",
                                      "A CENA MUDOU %+.0f %% SEM FG: REPITA", "СЦЕНА ИЗМЕНИЛАСЬ НА %+.0f %% БЕЗ FG: ПОВТОРИТЕ"),
                          drift.percent);
    }
    return "";
}

static void SaveFgComparison()
{
    const auto& c = IlionFgCompare::comparison;
    if (!c.hasReference || c.columns.empty())
        return;

    // One file per comparison, written again with every test
    static double fileOf = 0.0;
    static std::filesystem::path path;
    std::error_code ec;
    if (fileOf != c.referenceAt)
    {
        fileOf = c.referenceAt;
        SYSTEMTIME t;
        GetLocalTime(&t);
        const auto folder = Util::ExePath().parent_path() / L"ILION" / L"Benchmarks";
        std::filesystem::create_directories(folder, ec);
        path = folder / std::format(L"fg_compare_{:04}{:02}{:02}_{:02}{:02}{:02}.csv", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
    }

    std::ofstream file(path, std::ios::trunc);
    if (!file)
    {
        LOG_ERROR("ILION FG comparison: can't write {}", wstring_to_string(path.wstring()));
        return;
    }

    file << "fg,multiplier,base_fps,base_margin,final_fps,multiplier_measured,cost_percent,cost_margin,latency_change_percent,latency_margin,fps_limited,refused\n";
    file << std::format("no FG,1,{:.2f},{:.2f},{:.2f},{:.3f},0,0,{},{},{},\n", c.reference.base.mean, c.reference.base.margin, c.reference.finalFps,
                        c.reference.multiplier, c.reference.latency.valid ? "0" : "", c.reference.latency.valid ? "0" : "", c.reference.limited ? 1 : 0);
    for (const auto& column : c.columns)
    {
        for (size_t row = 2; row < column.cells.size(); row++)
        {
            const auto& cell = column.cells[row];
            if (!cell.measured)
                continue;
            if (cell.refusal != IlionFgCompare::Refusal::None)
            {
                static const char* const reasons[] = { "", "counters disagree", "multiplier not met", "not enough frames", "other counter" };
                file << std::format("{},{},,,,,,,,,,{}\n", column.provider, row, reasons[(int) cell.refusal]);
                continue;
            }
            const auto& f = cell.figures;
            const auto base = IlionFgCompare::ChangeOf(f.base, c.reference.base);
            const auto latency = IlionFgCompare::ChangeOf(f.latency, c.reference.latency);
            file << std::format("{},{},{:.2f},{:.2f},{:.2f},{:.3f},{:.2f},{:.2f},{},{},{},\n", column.provider, row, f.base.mean, f.base.margin, f.finalFps,
                                f.multiplier, -base.percent, base.margin, latency.valid ? std::format("{:.2f}", latency.percent) : std::string(),
                                latency.valid ? std::format("{:.2f}", latency.margin) : std::string(), f.limited ? 1 : 0);
        }
    }
    if (c.hasClosing)
        file << std::format("no FG (again),1,{:.2f},{:.2f},{:.2f},{:.3f},{:.2f},,,,{},\n", c.closing.base.mean, c.closing.base.margin, c.closing.finalFps,
                            c.closing.multiplier, -IlionFgCompare::ChangeOf(c.closing.base, c.reference.base).percent, c.closing.limited ? 1 : 0);
}

// What has to stay the same between the reference and every generator
static std::string CompareConditions(State& state)
{
    IFeature* upscaler = state.currentFeature;
    if (upscaler == nullptr || !upscaler->IsInited())
        return "";
    return StrFmt("%s %ux%u>%ux%u ll%d reg%d nr%d", upscaler->ShortName().c_str(), upscaler->RenderWidth(), upscaler->RenderHeight(),
                  upscaler->TargetWidth(), upscaler->TargetHeight(), (int) InputCommon::active_output(), (int) IlionRegulator::CurrentLevel(),
                  Config::Instance()->DlssNrEnabled.value_or_default() ? 1 : 0);
}

// Every present while a test runs: hands the counters over
static void FeedFgCompare(State& state, double nowMs, bool menuOpen)
{
    auto& c = IlionFgCompare::comparison;
    if (!c.Running())
        return;

    // The latency meter works only while something asks for it: through the reference and every test alike
    IlionLatency::MenuWants();

    IFGFeature* fg = state.CurrentFG();
    const bool own = fg != nullptr && fg->IsActive() && !fg->IsPaused();
    int asked = 0;
    const bool external = IlionDynamicMfg::ExternalGenerating(&asked);

    static double lastCheck = 0.0;
    static bool failed = false, dynamic = false;
    if (nowMs - lastCheck > 250.0)
    {
        lastCheck = nowMs;
        failed = IlionDynamicMfg::Get().backendError;
        dynamic = IlionDynamicMfg::BackendDynamic() || IlionDynamicMfg::DynamicEnabled();
    }

    IlionFgCompare::Input in;
    in.nowMs = nowMs;
    in.menuOpen = menuOpen;
    in.generating = own || external;
    in.live = !own;
    in.failed = external && failed;
    in.dynamic = dynamic;
    if (in.generating)
    {
        const char* name = own ? nullptr : NvngxFgName(state.activeFgNvngx);
        in.provider = own ? std::string(fg->Name()) : std::string(name != nullptr ? name : "DLSSG");
        in.asked = own ? (int) fg->GetInterpolatedFrameCount() + 1 : asked;
    }

    in.frames = IlionFgCompare::gameFrames.load(std::memory_order_relaxed);
    in.evaluations = state.dlssgFgEvaluations.load();
    in.presents = IlionFgCompare::presents.load(std::memory_order_relaxed);
    const auto latency = IlionLatency::ReadTotals();
    in.latencyFrames = latency.frames;
    in.latencyMs = latency.ms;

    // Only for the log: what the overlay's "to screen" adds, over the frames of this test DXGI told the refresh of
    static IlionLatency::Totals testStart;
    static auto lastPhase = IlionFgCompare::Phase::Idle;
    if (c.phase == IlionFgCompare::Phase::Measuring && lastPhase != c.phase)
        testStart = latency;
    lastPhase = c.phase;

    static uint64_t lastSynced = 0;
    const uint64_t synced = IlionFgCompare::syncedPresents.load(std::memory_order_relaxed);
    in.limited = synced != lastSynced || FrameLimit::targetFps() > 0.0f;
    lastSynced = synced;

    in.conditions = CompareConditions(state);

    const int before = c.stored;
    const auto phase = c.phase;
    c.Update(in);

    if (c.phase == IlionFgCompare::Phase::Changed && phase != c.phase)
        LOG_INFO("ILION FG comparison: stopped, the settings changed to {}", in.conditions);

    if (c.stored != before)
    {
        const double seen = (double) (latency.screenFrames - testStart.screenFrames);
        LOG_INFO("ILION FG comparison: of {} real frames {} seen on screen: to GPU end {:.2f} ms, to screen {:.2f} ms, presentation {}",
                 latency.frames - testStart.frames, (uint64_t) seen, seen > 0.0 ? (latency.screenGpuMs - testStart.screenGpuMs) / seen : 0.0,
                 seen > 0.0 ? (latency.screenMs - testStart.screenMs) / seen : 0.0, latency.presentation);
        const auto write = [](const std::string& name, const IlionFgCompare::Figures& f, IlionFgCompare::Refusal refusal)
        {
            LOG_INFO("ILION FG comparison: {}{}, base {:.1f} +-{:.1f}, final {:.1f}, {:.2f} per real frame, latency {}, counted by {}{}", name,
                     refusal != IlionFgCompare::Refusal::None ? " REFUSED" : "", f.base.mean, f.base.margin, f.finalFps, f.multiplier,
                     f.latency.valid ? std::format("{:.2f} +-{:.2f} ms", f.latency.mean, f.latency.margin) : std::string("not measured"),
                     f.markers ? "the game's markers" : "presents / evaluations", f.limited ? ", FPS LIMITED" : "");
        };
        if (in.generating)
        {
            // The one just kept is the newest
            for (const auto& column : c.columns)
                for (const auto& cell : column.cells)
                    if (cell.measured && cell.storedMs == nowMs)
                        write(column.provider, cell.figures, cell.refusal);
        }
        else
            write(c.hasClosing ? "no FG again" : "no FG", c.hasClosing ? c.closing : c.reference, c.referenceRefusal);
        SaveFgComparison();
    }
}

// The tests asked for with one press of Measure. The menu hides itself (it costs frames too), FG is switched as its own
// controls do, every step is measured, and then FG and the menu come back as they were. Opening the menu stops it
struct FgCompareRun
{
    static constexpr int AsItIs = -1; // the generator with the multiplier it has
    enum class End { None, Stopped, NoFg, StaysOn, TooLong };

    std::vector<int> steps; // frames to generate, 0: FG off
    size_t at = 0;
    bool active = false, applied = false, armed = false, seenHidden = false;
    double since = 0.0, readySince = 0.0;
    int stored = 0;
    End end = End::None;
    decltype(Config::Instance()->FGDLSSGOverrideInterpolationCount) before;
};
static FgCompareRun fgRun;

// The upscaling test hides the menu the same way
static bool benchHidMenu = false, benchSeenHidden = false;

static void CompareApplyFg(int frames)
{
    auto config = Config::Instance();
    if (frames == FgCompareRun::AsItIs)
        config->FGDLSSGOverrideInterpolationCount = fgRun.before;
    else
        config->FGDLSSGOverrideInterpolationCount = frames;
    StreamlineHooks::requestDlssgOptionsUpdate("FG comparison");
}

static void StartFgRun(State& state, std::vector<int> steps)
{
    auto& c = IlionFgCompare::comparison;
    if (!c.Running() || !c.hasReference || !c.SameConditions(CompareConditions(state)))
    {
        c.Start();
        c.Disarm();
        if (steps.empty() || steps.front() != 0)
            steps.insert(steps.begin(), 0);
    }
    fgRun = {};
    fgRun.steps = std::move(steps);
    fgRun.active = true;
    fgRun.before = Config::Instance()->FGDLSSGOverrideInterpolationCount;
    IlionFgCompare::testing = true;
    inputMenu = true; // as its key: hides the menu
    LOG_INFO("ILION FG comparison: {} tests asked for", fgRun.steps.size());
}

static void EndFgRun(FgCompareRun::End end, bool menuOpen)
{
    fgRun.active = false;
    fgRun.end = end;
    IlionFgCompare::testing = false;
    if (end != FgCompareRun::End::None && IlionFgCompare::comparison.phase != IlionFgCompare::Phase::Changed)
        IlionFgCompare::comparison.Disarm();
    CompareApplyFg(FgCompareRun::AsItIs);
    if (!menuOpen)
        inputMenu = true;
    LOG_INFO("ILION FG comparison: run ended ({})", (int) end);
}

static void UpdateFgCompare(State& state, double nowMs, bool menuOpen)
{
    if (benchHidMenu)
    {
        const auto test = IlionBenchmark::GetState();
        const bool busy = IlionBenchmark::Running() || test == IlionBenchmark::State::Processing;
        benchSeenHidden = benchSeenHidden || !menuOpen;
        if (benchSeenHidden && (menuOpen || !busy))
        {
            if (!menuOpen)
                inputMenu = true;
            benchHidMenu = benchSeenHidden = IlionFgCompare::benchTesting = false;
        }
    }

    auto& run = fgRun;
    auto& c = IlionFgCompare::comparison;
    if (!run.active)
        return;

    run.seenHidden = run.seenHidden || !menuOpen;
    if (menuOpen)
    {
        if (run.seenHidden)
            EndFgRun(FgCompareRun::End::Stopped, true);
        return;
    }

    const int step = run.steps[run.at];
    if (!run.applied)
    {
        // Already so: nothing is sent
        int asked = 0;
        const bool on = IlionDynamicMfg::ExternalGenerating(&asked);
        if (step == 0 ? on : !on || (step > 0 && asked != step + 1))
            CompareApplyFg(step);
        run.applied = true;
        run.armed = false;
        run.since = nowMs;
        run.readySince = 0.0;
    }

    if (!run.armed)
    {
        if (Nvngx_FG::SwitchPending())
            run.since = nowMs;

        int asked = 0;
        const bool on = IlionDynamicMfg::ExternalGenerating(&asked);
        const double waited = nowMs - run.since;
        // A generator that doesn't take the count asked for is measured too, under the multiplier it gives
        const bool there = step == 0 ? !on : on && (step < 0 || asked == step + 1 || waited > 4000.0);
        if (!there)
        {
            run.readySince = 0.0;
            if (waited > 10000.0)
                EndFgRun(step == 0 ? FgCompareRun::End::StaysOn : FgCompareRun::End::NoFg, false);
            return;
        }
        if (run.readySince <= 0.0)
            run.readySince = nowMs;
        if (nowMs - run.readySince < 500.0)
            return;
        c.Arm();
        run.armed = true;
        run.stored = c.stored;
        run.since = nowMs;
    }

    FeedFgCompare(state, nowMs, false);

    if (c.stored != run.stored)
    {
        // Without a reference nothing after it can be compared
        run.applied = false;
        if (++run.at >= run.steps.size() || !c.hasReference)
            EndFgRun(FgCompareRun::End::None, false);
        return;
    }

    using P = IlionFgCompare::Phase;
    const bool stuck = c.phase == P::NotLive || c.phase == P::Failed || c.phase == P::Dynamic || c.phase == P::Changed;
    if (c.phase == P::Changed || nowMs - run.since > (stuck ? 6000.0 : 45000.0))
        EndFgRun(FgCompareRun::End::TooLong, false);
}

// One line: what runs, how the last run ended, or what to do now
static std::string CompareLine()
{
    using P = IlionFgCompare::Phase;
    using E = FgCompareRun::End;
    const auto& c = IlionFgCompare::comparison;
    if (fgRun.active)
    {
        if (!fgRun.armed)
            return CompareText("SWITCHING FG...", "CAMBIANDO EL FG...", "TROCANDO O FG...", "ПЕРЕКЛЮЧЕНИЕ FG...");
        return CompareStatus() + (fgRun.steps.size() > 1 ? StrFmt("  [%d/%d]", (int) fgRun.at + 1, (int) fgRun.steps.size()) : std::string());
    }
    switch (fgRun.end)
    {
    case E::Stopped:
        return CompareText("STOPPED: THE MENU WAS OPENED", "INTERRUMPIDO: SE ABRIÓ EL MENÚ", "INTERROMPIDO: O MENU FOI ABERTO", "ПРЕРВАНО: ОТКРЫТО МЕНЮ");
    case E::NoFg:
        return CompareText("FG DIDN'T START: TURN ON DLSS FG IN THE GAME", "EL FG NO ARRANCÓ: ACTIVA DLSS FG EN EL JUEGO", "O FG NÃO INICIOU: ATIVE O DLSS FG NO JOGO",
                           "FG НЕ ЗАПУСТИЛСЯ: ВКЛЮЧИТЕ DLSS FG В ИГРЕ");
    case E::StaysOn:
        return CompareText("FG COULDN'T BE TURNED OFF", "NO SE PUDO APAGAR EL FG", "NÃO FOI POSSÍVEL DESLIGAR O FG", "НЕ УДАЛОСЬ ВЫКЛЮЧИТЬ FG");
    case E::TooLong:
        if (c.phase == P::Ready)
            return CompareText("IT TOOK TOO LONG: MEASURE AGAIN", "TARDÓ DEMASIADO: MIDE OTRA VEZ", "DEMOROU DEMAIS: MEÇA DE NOVO", "СЛИШКОМ ДОЛГО: ИЗМЕРЬТЕ СНОВА");
        break;
    default:
        break;
    }
    if (!c.hasReference && c.referenceRefusal == IlionFgCompare::Refusal::None)
        return CompareText("STAND STILL AND PRESS MEASURE", "QUÉDATE QUIETO Y PULSA MEDIR", "FIQUE PARADO E APERTE MEDIR", "СТОЙТЕ НА МЕСТЕ И НАЖМИТЕ ИЗМЕРИТЬ");
    return CompareStatus();
}

// Russian letters that spin and settle from left to right into the text, during its first moments
static std::string CompareSpin(const std::string& text, double sinceMs)
{
    if (sinceMs < 0.0 || sinceMs > 900.0)
        return text;

    static const char* const letters[] = { "Ж", "Щ", "Ф", "Ц", "Ч", "Ш", "Э", "Ю", "Я", "Б", "Г", "Д", "Л", "П", "И", "Й" };
    std::string out;
    size_t index = 0;
    for (size_t i = 0; i < text.size(); index++)
    {
        size_t length = 1;
        while (i + length < text.size() && ((unsigned char) text[i + length] & 0xC0) == 0x80)
            length++;
        if (text[i] == ' ' || sinceMs > 350.0 + 30.0 * (double) index)
            out.append(text, i, length);
        else
            out += letters[((size_t) (sinceMs / 55.0) * 7 + index * 5) % std::size(letters)];
        i += length;
    }
    return out;
}

// The screen both halves of Benchmark and the game's screen share
struct CompareScreen
{
    ImDrawList* draw;
    ImFont* font = IlionTheme::crtFont != nullptr ? IlionTheme::crtFont : ImGui::GetFont();
    ImFont* bigFont = IlionTheme::crtTitleFont != nullptr ? IlionTheme::crtTitleFont : font;

    static ImU32 Col(float r, float g, float b, float a = 1.0f) { return ImGui::ColorConvertFloat4ToU32(toneMapColor(ImVec4(r, g, b, a))); }
    const ImU32 white = Col(1.00f, 1.00f, 1.00f), middle = Col(1.00f, 0.82f, 0.15f), pale = Col(0.78f, 0.84f, 0.76f), worst = Col(1.00f, 0.30f, 0.24f);
    const ImU32 amber = Col(1.00f, 0.72f, 0.10f), bright = Col(1.00f, 0.86f, 0.35f), dim = Col(0.62f, 0.50f, 0.18f), best = Col(0.45f, 1.00f, 0.45f),
                rule = Col(1.00f, 0.72f, 0.10f, 0.28f), warn = Col(1.00f, 0.38f, 0.16f);

    void Back(const ImVec2& pos, float width, float height, float fs) const
    {
        const ImVec2 max(pos.x + width, pos.y + height);
        draw->AddRectFilled(pos, max, Col(0.020f, 0.125f, 0.055f, 0.94f), fs * 0.35f);
        for (float y = pos.y + 2.0f; y < max.y - 1.0f; y += 4.0f)
            draw->AddLine(ImVec2(pos.x + 2.0f, y), ImVec2(max.x - 2.0f, y), Col(0.0f, 0.0f, 0.0f, 0.22f));
        draw->AddRect(pos, max, Col(0.20f, 0.50f, 0.25f, 0.9f), fs * 0.35f, 0, 1.5f);
    }

    // Never wider than its room: the size goes down instead of being cut. align 0 left, 1 right, 2 centre
    void Text(ImFont* f, float size, float x, float y, float room, ImU32 colour, const std::string& s, int align = 0) const
    {
        float w = f->CalcTextSizeA(size, FLT_MAX, 0.0f, s.c_str()).x;
        if (w > room && w > 0.0f)
        {
            const float less = std::floor(size * room / w);
            y += (size - less) * 0.5f;
            size = less;
            w = f->CalcTextSizeA(size, FLT_MAX, 0.0f, s.c_str()).x;
        }
        const ImVec2 at(std::floor(align == 1 ? x + room - w : align == 2 ? x + (room - w) * 0.5f : x), std::floor(y));
        draw->AddText(f, size, ImVec2(at.x + 1.0f, at.y + 1.0f), Col(0.0f, 0.0f, 0.0f, 0.6f), s.c_str());
        draw->AddText(f, size, at, colour, s.c_str());
    }

    void Rule(float x, float y, float width) const { draw->AddLine(ImVec2(x, y), ImVec2(x + width, y), rule); }
};

// One column per generator, its multipliers one under another; each cell: cost, latency, real -> final FPS.
// height 0: only the height it needs with that size of letter. title: on the game's screen
static float DrawFgCompareTable(ImDrawList* draw, const ImVec2& pos, float width, float height, float fs, double nowMs, bool title)
{
    using namespace IlionFgCompare;
    const auto& c = comparison;

    int rows = 4;
    for (const auto& column : c.columns)
        for (int row = 5; row <= kMaxMultiplier; row++)
            if (column.cells[(size_t) row].measured)
                rows = std::max(rows, row);

    const std::string warning = CompareWarning();
    const float pad = std::floor(fs * 0.6f), line = std::floor(fs * 1.18f), gap = std::floor(fs * 0.4f);
    const float head = line * (title ? 2.5f : 1.3f) + line * 1.15f + (warning.empty() ? 0.0f : line * 1.1f);
    const float needed = pad * 2.0f + head + (line * 3.0f + gap) * (float) (rows - 1);
    if (draw == nullptr)
        return needed;
    if (height <= 0.0f)
        height = needed;
    const float rowHeight = std::floor((height - pad * 2.0f - head) / (float) (rows - 1));

    const CompareScreen screen { draw };
    screen.Back(pos, width, height, fs);
    const float x = pos.x + pad, inner = width - pad * 2.0f;
    float y = pos.y + pad;

    if (title)
    {
        screen.Text(screen.bigFont, std::floor(fs * 1.05f), x, y, inner, screen.amber,
                    CompareText("ILION \xC2\xB7 FG COMPARISON", "ILION \xC2\xB7 COMPARADOR DE FG", "ILION \xC2\xB7 COMPARADOR DE FG", "ИЛИОН \xC2\xB7 СРАВНЕНИЕ FG"));
        y += line * 1.2f;
    }
    screen.Text(screen.font, fs, x, y, inner * 0.62f, screen.amber, CompareLine());
    screen.Text(screen.bigFont, fs, x + inner * 0.64f, y, inner * 0.36f, c.hasReference ? screen.bright : screen.dim,
                c.hasReference ? CompareSpin(StrFmt("%s %.0f FPS", CompareText("NO FG", "SIN FG", "SEM FG", "БЕЗ FG"), c.reference.base.mean) +
                                            (c.reference.latency.valid ? StrFmt(" \xC2\xB7 %.1f ms", c.reference.latency.mean) : std::string()),
                                        nowMs - c.referenceAt)
                               : std::string(CompareText("NO FG  ---", "SIN FG  ---", "SEM FG  ---", "БЕЗ FG  ---")),
                1);
    y += line * 1.3f;
    if (!warning.empty())
    {
        screen.Text(screen.font, fs, x, y, inner, screen.warn, warning);
        y += line * 1.1f;
    }

    const int shown = std::max(3, (int) c.columns.size());
    const float labels = std::floor(fs * 2.4f), columnWidth = (inner - labels) / (float) shown, side = std::floor(fs * 0.3f), room = columnWidth - side * 2.0f;
    screen.Rule(x, y - fs * 0.12f, inner);

    for (int i = 0; i < shown; i++)
    {
        const float cx = x + labels + columnWidth * (float) i;
        const bool used = i < (int) c.columns.size();
        std::string name = used ? c.columns[(size_t) i].provider : std::string("\xC2\xB7 \xC2\xB7 \xC2\xB7");
        std::transform(name.begin(), name.end(), name.begin(), [](unsigned char ch) { return ch < 128 ? (char) std::toupper(ch) : (char) ch; });
        screen.Text(screen.font, fs, cx + side, y, room, used ? screen.white : screen.dim, name, 2);
        draw->AddLine(ImVec2(cx, y), ImVec2(cx, pos.y + height - pad), screen.rule);
    }
    y += line * 1.15f;

    for (int row = 2; row <= rows; row++)
    {
        screen.Rule(x, y - fs * 0.12f, inner);
        const float top = y + std::floor((rowHeight - line * 3.0f) * 0.5f), middle = top + line;
        screen.Text(screen.bigFont, std::floor(fs * 1.3f), x, middle - fs * 0.15f, labels - side, screen.amber, StrFmt("\xC3\x97%d", row));

        // Colours of the row, by percentage: green the lowest, red the highest, yellow between them. Two that differ by
        // less than their margins and 3 points are a tie and share the colour; all tied, or alone in its row: yellow
        const auto rank = [&](size_t index, bool latency) -> ImU32
        {
            const auto change = [&](size_t i)
            {
                const auto& cell = c.columns[i].cells[(size_t) row];
                if (!cell.measured || cell.refusal != Refusal::None)
                    return Change {};
                auto r = latency ? ChangeOf(cell.figures.latency, c.reference.latency) : ChangeOf(cell.figures.base, c.reference.base);
                if (!latency)
                    r.percent = -r.percent;
                return r;
            };
            const auto mine = change(index);
            Change lowest = mine, highest = mine;
            for (size_t i = 0; i < c.columns.size(); i++)
            {
                const auto other = change(i);
                if (other.valid && other.percent < lowest.percent)
                    lowest = other;
                if (other.valid && other.percent > highest.percent)
                    highest = other;
            }
            const bool low = !Leads(lowest, mine), high = !Leads(mine, highest);
            return low == high ? screen.middle : low ? screen.best : screen.worst;
        };

        for (int i = 0; i < shown; i++)
        {
            const float cx = x + labels + columnWidth * (float) i + side;
            const Cell* cell = i < (int) c.columns.size() ? &c.columns[(size_t) i].cells[(size_t) row] : nullptr;
            if (cell == nullptr || !cell->measured)
            {
                screen.Text(screen.font, fs, cx, middle, room, screen.dim, "- - -", 2);
                continue;
            }
            if (cell->refusal != Refusal::None)
            {
                screen.Text(screen.font, fs, cx, middle, room, screen.warn, CompareRefusalText(cell->refusal), 2);
                continue;
            }

            const double since = nowMs - cell->storedMs;
            const auto& f = cell->figures;
            const auto base = ChangeOf(f.base, c.reference.base);
            const std::string costText = base.Same()          ? std::string(CompareText("COST", "COSTE", "CUSTO", "ЦЕНА")) + " \xE2\x89\x88 0 %"
                                         : base.percent > 0.0 ? StrFmt("%s %.0f %%", CompareText("GAIN", "GANA", "GANHA", "ВЫИГРЫШ"), base.percent)
                                                              : StrFmt("%s %.0f %%", CompareText("COST", "COSTE", "CUSTO", "ЦЕНА"), -base.percent);
            screen.Text(screen.font, fs, cx, top, room, rank((size_t) i, false), CompareSpin(costText, since), 2);

            const auto latency = ChangeOf(f.latency, c.reference.latency);
            const char* label = CompareText("LAT.", "LAT.", "LAT.", "ЗАД.");
            // Before and after, the two figures the overlay gives: no percentage, it covers only the game and the GPU
            const std::string latencyText = !latency.valid ? StrFmt("%s %s", label, CompareText("N/A", "N/D", "N/D", "Н/Д"))
                                                           : StrFmt("%s %.1f \xE2\x86\x92 %.1f ms", label, c.reference.latency.mean, f.latency.mean);
            screen.Text(screen.font, fs, cx, middle, room, !latency.valid ? screen.dim : rank((size_t) i, true), CompareSpin(latencyText, since), 2);
            screen.Text(screen.font, fs, cx, middle + line, room, screen.pale, CompareSpin(StrFmt("%.0f \xE2\x86\x92 %.0f FPS", f.base.mean, f.finalFps), since), 2);
        }
        y += rowHeight;
    }
    return height;
}

// On the game's screen, at the bottom, with the menu closed
static void DrawFgCompareOnScreen(const ImGuiIO& io, double nowMs)
{
    ImDrawList* draw = ImGui::GetBackgroundDrawList();
    const float fs = std::floor(std::max(13.0f, io.DisplaySize.y / 1080.0f * 21.0f));

    // While something is measured only a strip: drawing the whole table every frame would cost frames to the test
    if (benchHidMenu || fgRun.active)
    {
        const std::string text = fgRun.active ? CompareLine() : std::string(CompareText("UPSCALING TEST", "PRUEBA DE ESCALADO", "TESTE DE ESCALONAMENTO", "ТЕСТ МАСШТАБИРОВАНИЯ")) + " \xC2\xB7 " +
                                 (IlionBenchmark::GetState() == IlionBenchmark::State::Recording
                                      ? StrFmt("%s %.0f/%d s", CompareText("MEASURING", "MIDIENDO", "MEDINDO", "ИЗМЕРЕНИЕ"), IlionBenchmark::ElapsedMs() / 1000.0, IlionBenchmark::RequestedSeconds())
                                      : std::string(CompareText("STABILISING", "ESTABILIZANDO", "ESTABILIZANDO", "СТАБИЛИЗАЦИЯ")));
        const CompareScreen screen { draw };
        const float width = fs * 28.0f, height = fs * 2.0f;
        const ImVec2 pos(std::floor((io.DisplaySize.x - width) * 0.5f), std::floor(io.DisplaySize.y - height - fs));
        screen.Back(pos, width, height, fs);
        screen.Text(screen.font, fs, pos.x + fs, pos.y + fs * 0.45f, width - fs * 2.0f, screen.amber, text, 2);
        return;
    }

    if (!IlionFgCompare::onScreen || !IlionFgCompare::comparison.hasReference)
        return;
    const float width = std::floor(std::min(io.DisplaySize.x * 0.94f, fs * (3.6f + 11.0f * (float) std::max<size_t>(3, IlionFgCompare::comparison.columns.size()))));
    const float height = DrawFgCompareTable(nullptr, ImVec2(), width, 0.0f, fs, nowMs, true);
    DrawFgCompareTable(draw, ImVec2(std::floor((io.DisplaySize.x - width) * 0.5f), std::floor(io.DisplaySize.y - height - fs)), width, 0.0f, fs, nowMs, true);
}

// A small key of a row of options, lit on the one in use
static bool CompareKey(const char* label, bool on, float width)
{
    if (!IlionTheme::shell)
        return IlionTheme::RadioButton(label, on);

    ImGuiWindow* window = ImGui::GetCurrentWindow();
    if (window->SkipItems)
        return false;
    const ImGuiID id = window->GetID(label);
    const ImVec2 pos = window->DC.CursorPos, text = ImGui::CalcTextSize(label, nullptr, true);
    const ImRect box(pos, ImVec2(pos.x + width, pos.y + ImGui::GetFrameHeight()));
    ImGui::ItemSize(box, ImGui::GetStyle().FramePadding.y);
    if (!ImGui::ItemAdd(box, id))
        return false;
    bool hovered = false, held = false;
    const bool pressed = ImGui::ButtonBehavior(box, id, &hovered, &held);
    ImGui::RenderNavCursor(box, id);
    IlionTheme::ShellKey(window->DrawList, box.Min, box.Max, on, hovered, held && hovered);
    window->DrawList->AddText(ImVec2(std::floor(box.Min.x + (width - text.x) * 0.5f), std::floor(box.Min.y + (box.GetHeight() - text.y) * 0.5f)),
                              on && IlionTheme::Design() ? ImGui::GetColorU32(IlionTheme::OnAccent) : ImGui::GetColorU32(ImGuiCol_Text), label,
                              ImGui::FindRenderedTextEnd(label));
    return pressed;
}

// The generators this comparison can switch: the game's DLSSG through NVNGX, nothing of ILION's own outputs
static bool CompareLive(const State& state)
{
    return state.activeFgInput == FGInput::NvngxFG && state.activeFgOutput == FGOutput::NoFG &&
           Config::Instance()->FGInput.value_or_default() == FGInput::NvngxFG;
}

// Off, x2, x3...: the FG switch and its multiplier
static void RenderCompareMultiplier(float room)
{
    auto config = Config::Instance();
    const int limit = std::clamp(IlionDynamicMfg::MaxCountLimit(), 1, 5);
    const float gap = ImGui::GetStyle().ItemInnerSpacing.x;
    const char* off = CompareText("Off", "Sin FG", "Sem FG", "Без FG");
    float offWidth = ImGui::CalcTextSize(off).x + ImGui::GetStyle().FramePadding.x * 2.0f;
    float width = std::floor(std::min(ImGui::GetFontSize() * 3.0f, (room - offWidth) / (float) limit - gap));
    if (IlionTheme::Design()) // all of one size
        offWidth = width = std::floor((room - gap * limit) / (float) (limit + 1));

    int asked = 0;
    const bool on = IlionDynamicMfg::ExternalGenerating(&asked);
    const auto& set = config->FGDLSSGOverrideInterpolationCount;
    const int now = set.has_value() ? set.value() : on ? asked - 1 : 0;

    for (int count = 0; count <= limit; count++)
    {
        if (count > 0)
            ImGui::SameLine(0.0f, gap);
        if (!CompareKey(count == 0 ? StrFmt("%s###fgCmp0", off).c_str() : StrFmt("%dX###fgCmp%d", count + 1, count).c_str(), now == count, count == 0 ? offWidth : width))
            continue;
        if (count > 0 && IlionDynamicMfg::DynamicEnabled())
            IlionDynamicMfg::SetDynamicEnabled(false); // a fixed multiplier was chosen
        config->FGDLSSGOverrideInterpolationCount = count;
        StreamlineHooks::requestDlssgOptionsUpdate(count == 0 ? "FG off" : "multiplier");
        fgRun.end = FgCompareRun::End::None;
    }
}

// The menu comes back with the mouse still on Measure: its tip would cover the result, so it waits for the mouse to move
static ImVec2 compareTipMouse(-1.0f, -1.0f);
static bool compareTipHeld = false;

static bool CompareTipWanted()
{
    if (!ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
        return false;
    const ImVec2 mouse = ImGui::GetIO().MousePos;
    if (compareTipHeld && std::fabs(mouse.x - compareTipMouse.x) + std::fabs(mouse.y - compareTipMouse.y) < ImGui::GetFontSize() * 0.5f)
        return false;
    compareTipHeld = false;
    return true;
}

static void HoldCompareTip()
{
    compareTipMouse = ImGui::GetIO().MousePos;
    compareTipHeld = true;
}

static void RenderCompareKeys(State& state, bool blocked)
{
    auto& c = IlionFgCompare::comparison;
    const bool live = CompareLive(state);
    const int limit = std::clamp(IlionDynamicMfg::MaxCountLimit(), 1, 3);

    ImGui::BeginDisabled(!live || blocked);
    if (IlionTheme::LampButton(StrFmt("%s###fgCompareStart", CompareText("Measure", "Medir", "Medir", "Измерить")).c_str(), IlionTheme::Lamp::Green))
    {
        HoldCompareTip();
        StartFgRun(state, { IlionDynamicMfg::ExternalGenerating() ? FgCompareRun::AsItIs : 0 });
    }
    if (CompareTipWanted())
        WrappedTooltip("%s", CompareText("Stand still: the menu hides, what is chosen is measured for 13 s and the menu comes back. The first time the game without FG is measured before, by itself. "
                                         "Cost: real frames lost against playing without FG. Latency: without FG \xE2\x86\x92 with this FG, the time from the start of the frame in the game to the end of the GPU work of the real frame, "
                                         "with what the generator holds it included; not the mouse nor the monitor. \xE2\x89\x88 0: inside the margin of error. Colour, among the generators of one row: green the lowest, yellow the middle or a tie, red the highest. "
                                         "A limit set inside the game can't be seen from here: turn it off.",
                                         "Quédate quieto: el menú se oculta, se mide 13 s lo elegido y el menú vuelve. La primera vez mide antes, él solo, el juego sin FG. "
                                         "Coste: fotogramas reales perdidos frente a jugar sin FG. Latencia: sin FG \xE2\x86\x92 con este FG, el tiempo desde que el juego inicia el fotograma hasta que la GPU termina el fotograma real, "
                                         "incluido lo que lo retiene el generador; no incluye el ratón ni el monitor. \xE2\x89\x88 0: dentro del margen de error. Color, entre los generadores de una misma fila: verde el menor, amarillo el del medio o un empate, rojo el mayor. "
                                         "Un límite puesto dentro del juego no se ve desde aquí: quítalo.",
                                         "Fique parado: o menu some, o escolhido é medido por 13 s e o menu volta. Na primeira vez mede antes, sozinho, o jogo sem FG. "
                                         "Custo: quadros reais perdidos em relação a jogar sem FG. Latência: sem FG \xE2\x86\x92 com este FG, o tempo desde que o jogo inicia o quadro até a GPU terminar o quadro real, "
                                         "incluindo o que o gerador o retém; não inclui o mouse nem o monitor. \xE2\x89\x88 0: dentro da margem de erro. Cor, entre os geradores da mesma linha: verde o menor, amarelo o do meio ou empate, vermelho o maior. "
                                         "Um limite dentro do jogo não é visto daqui: desligue-o.",
                                         "Стойте на месте: меню скроется, выбранное измеряется 13 с, и меню вернётся. В первый раз сначала сама измеряется игра без FG. "
                                         "Цена: реальные кадры, потерянные относительно игры без FG. Задержка: без FG \xE2\x86\x92 с этим FG, время от начала кадра в игре до конца работы GPU над реальным кадром, "
                                         "включая удержание генератором; без мыши и монитора. \xE2\x89\x88 0: в пределах погрешности. Цвет среди генераторов одной строки: зелёный — меньше всех, жёлтый — середина или ничья, красный — больше всех. "
                                         "Лимит внутри игры отсюда не виден: отключите его."));

    const std::string all = limit > 1 ? StrFmt("%s 2X-%dX", CompareText("Measure", "Medir", "Medir", "Измерить"), limit + 1) : std::string();
    if (limit > 1)
    {
        IlionTheme::SameLineIfFits(all.c_str());
        if (IlionTheme::LampButton((all + "###fgCompareAll").c_str(), IlionTheme::Lamp::Green))
        {
            if (IlionDynamicMfg::DynamicEnabled())
                IlionDynamicMfg::SetDynamicEnabled(false);
            std::vector<int> steps;
            for (int count = 1; count <= limit; count++)
                steps.push_back(count);
            HoldCompareTip();
            StartFgRun(state, steps);
        }
        if (CompareTipWanted())
            WrappedTooltip("%s", CompareText("Fills the whole column of this generator, one multiplier after another. Open the menu to stop it.",
                                             "Rellena la columna entera de este generador, un multiplicador tras otro. Abre el menú para pararlo.",
                                             "Preenche a coluna inteira deste gerador, um multiplicador após o outro. Abra o menu para parar.",
                                             "Заполняет весь столбец генератора, множитель за множителем. Откройте меню, чтобы остановить."));
    }
    ImGui::EndDisabled();

    const char* clear = CompareText("Clear", "Limpiar", "Limpar", "Очистить");
    IlionTheme::SameLineIfFits(clear);
    ImGui::BeginDisabled(!c.hasReference && fgRun.end == FgCompareRun::End::None && c.referenceRefusal == IlionFgCompare::Refusal::None);
    if (IlionTheme::LampButton(StrFmt("%s###fgCompareClear", clear).c_str(), IlionTheme::Lamp::Neutral))
    {
        c = {};
        fgRun = {};
    }
    ImGui::EndDisabled();
}

// The largest letter with which the table fits
static float CompareFontFor(float height)
{
    float fs = std::floor(ImGui::GetFontSize() * 1.05f);
    while (fs > 9.0f && DrawFgCompareTable(nullptr, ImVec2(), 0.0f, 0.0f, fs, 0.0, false) > height)
        fs -= 1.0f;
    return fs;
}

// The other half's screen: the figures of the upscaling test, two columns of name and value
static void DrawBenchScreen(ImDrawList* draw, const ImVec2& pos, float width, float height, const std::string& status, const std::string& average,
                            const std::string& what, bool whatConfirmed, const std::vector<std::pair<std::string, std::string>>& rows, const std::string& foot, bool footBad)
{
    const float lines = 1.3f + 1.15f + 1.15f * (float) ((rows.size() + 1) / 2) + (foot.empty() ? 0.0f : 1.15f);
    float fs = std::floor(ImGui::GetFontSize() * 1.05f);
    while (fs > 9.0f && std::floor(fs * 0.6f) * 2.0f + std::floor(fs * 1.18f) * lines > height)
        fs -= 1.0f;
    const float pad = std::floor(fs * 0.6f), line = std::floor(fs * 1.18f);

    const CompareScreen screen { draw };
    screen.Back(pos, width, height, fs);
    const float x = pos.x + pad, inner = width - pad * 2.0f;
    float y = pos.y + pad;
    screen.Text(screen.font, fs, x, y, inner * 0.68f, screen.amber, status);
    screen.Text(screen.bigFont, fs, x + inner * 0.70f, y, inner * 0.30f, average.empty() ? screen.dim : screen.bright, average.empty() ? std::string("---  FPS") : average, 1);
    y += line * 1.3f;
    screen.Rule(x, y - fs * 0.12f, inner);
    screen.Text(screen.font, fs, x, y, inner, whatConfirmed ? screen.amber : screen.warn, what);
    y += line * 1.15f;
    screen.Rule(x, y - fs * 0.12f, inner);

    const size_t half = (rows.size() + 1) / 2;
    const float bottom = pos.y + height - pad - (foot.empty() ? 0.0f : line * 1.15f);
    const float step = std::floor(std::min((bottom - y) / (float) std::max<size_t>(half, 1), line * 1.9f)), middle = x + inner * 0.5f, side = std::floor(fs * 0.6f);
    draw->AddLine(ImVec2(middle, y), ImVec2(middle, bottom), screen.rule);
    for (size_t i = 0; i < rows.size(); i++)
    {
        const float cx = i < half ? x : middle + side, room = inner * 0.5f - side, cy = y + step * (float) (i % half) + (step - fs) * 0.5f;
        const float valueWidth = std::min(screen.font->CalcTextSizeA(fs, FLT_MAX, 0.0f, rows[i].second.c_str()).x, room * 0.62f);
        screen.Text(screen.font, fs, cx, cy, room - valueWidth - side * 0.5f, screen.amber, rows[i].first);
        screen.Text(screen.font, fs, cx + room - valueWidth, cy, valueWidth + 1.0f, rows[i].second == "---" ? screen.dim : screen.bright, rows[i].second, 1);
    }
    if (!foot.empty())
    {
        screen.Rule(x, bottom + fs * 0.05f, inner);
        screen.Text(screen.font, fs, x, bottom + fs * 0.2f, inner, footBad ? screen.warn : screen.amber, foot);
    }
}
