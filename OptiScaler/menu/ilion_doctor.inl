// ILION designs: what the Doctor (misc/IlionDoctor.h) is fed with. It works only with the new designs, turned on
// and while frames are generated; otherwise every call returns at once. All of it is counted already for the information
// panel, except the latency: its meter runs two seconds of every fifteen while playing.

static IlionDoctor::Doctor gDoctor;
static bool gDoctorOn = false;         // watching: the Doctor turned on and the game rendering
static bool gDoctorGenerating = false; // with frame generation, or without it

// The meter drops its samples when what reduces the latency changes
static int LatencyReducerId()
{
    return 1 + (int) InputCommon::active_output() * 2 + (InputCommon::active_output() != LowLatencyMode::None ? 1 : 0) + 1000 * IlionRegulator::CurrentLevel();
}

// The game's own video memory and what Windows lets it use
static bool GameVideoMemory(double& usedGb, double& share)
{
    static std::atomic<IDXGIAdapter3*> adapter { nullptr };
    static std::once_flag asked;
    std::call_once(asked,
                   []
                   {
                       // Out of the game's present: a factory takes milliseconds
                       std::thread(
                           []
                           {
                               State::Instance().vulkanSkipHooks = true;
                               const auto gpu = IdentifyGpu::getPrimaryGpu();
                               ScopedSkipSpoofingThread skipSpoofing {};
                               ScopedCreatingD3DDevice creating {};
                               Microsoft::WRL::ComPtr<IDXGIFactory4> factory;
                               DxgiProxy::Init();
                               if (DxgiProxy::CreateDxgiFactory_()(__uuidof(IDXGIFactory4), (IDXGIFactory**) factory.GetAddressOf()) != S_OK || factory == nullptr)
                                   return;
                               IDXGIAdapter3* found = nullptr;
                               if (SUCCEEDED(factory->EnumAdapterByLuid(gpu.luid, IID_PPV_ARGS(&found))))
                                   adapter.store(found, std::memory_order_release); // kept while the game runs
                           })
                           .detach();
                   });
    IDXGIAdapter3* const from = adapter.load(std::memory_order_acquire);
    DXGI_QUERY_VIDEO_MEMORY_INFO info {};
    if (from == nullptr || FAILED(from->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &info)) || info.Budget == 0 || info.CurrentUsage == 0)
        return false;
    usedGb = (double) info.CurrentUsage / (1024.0 * 1024.0 * 1024.0);
    share = (double) info.CurrentUsage * 100.0 / (double) info.Budget;
    return true;
}

static void FeedDoctor(State& state, decltype(Config::Instance()) config, double now, bool menuOpen, bool upscaling)
{
    static double nextSecond = 0.0, lastSecond = 0.0, generatedAt = 0.0;
    static int second = 0;
    static uint64_t lastFrames = 0, lastEvaluations = 0, lastPresents = 0;
    static int counter = 0; // 0 the game's marks, 1 evaluations of its DLSSG, 2 presents
    static double usedGb = -1.0, share = -1.0;

    if (!config->MenuDoctor.value_or_default() || !UiDesignShown(config))
    {
        if (gDoctorOn)
            gDoctor.Clear();
        gDoctorOn = false;
        return;
    }

    const uint64_t frames = IlionFgCompare::gameFrames.load(std::memory_order_relaxed), evaluations = state.dlssgFgEvaluations.load(),
                   presents = IlionFgCompare::presents.load(std::memory_order_relaxed);
    gDoctor.Frame(now, counter == 0 ? frames : counter == 1 ? evaluations : presents, gDoctorOn && !menuOpen);
    if (gDoctorOn && second < 2)
        IlionLatency::MenuWants();
    if (now < nextSecond)
        return;
    nextSecond = now + 1000.0;

    IFGFeature* fg = state.CurrentFG();
    const bool own = fg != nullptr && fg->IsActive() && !fg->IsPaused(), generating = own || IlionDynamicMfg::ExternalGenerating();
    if (generating)
        generatedAt = now;

    // Without frame generation the game's own frames are the ones it presents. A short stop of the generator (a menu of
    // the game) is neither one thing nor the other: nothing is judged then
    const bool marks = frames != lastFrames;
    counter = marks ? 0 : generating && evaluations != lastEvaluations ? 1 : 2;
    const uint64_t counted = marks ? frames - lastFrames : presents - lastPresents;
    const double elapsed = lastSecond > 0.0 ? now - lastSecond : 0.0;
    lastFrames = frames;
    lastEvaluations = evaluations;
    lastPresents = presents;
    lastSecond = now;

    gDoctorOn = generating || ((marks || upscaling) && now - generatedAt > 3000.0);
    if (!gDoctorOn)
    {
        second = 0;
        return;
    }
    gDoctorGenerating = generating;

    const auto status = IlionDynamicMfg::Get();
    IlionDoctor::Reading reading;
    reading.realFps = status.baseMeasured && status.baseFps > 0.0f ? status.baseFps : -1.0;
    reading.finalFps = status.finalMeasured && status.finalFps > 0.0f ? status.finalFps : -1.0;
    reading.asked = status.requested;
    reading.applied = status.appliedSource == IlionDynamicMfg::AppliedSource::Measured || status.appliedSource == IlionDynamicMfg::AppliedSource::Own ? status.multiplier : 0;
    reading.times = status.ratioX100 / 100.0;
    // The dynamic modes choose their count: none is asked for
    if (IlionDynamicMfg::BackendDynamic() || IlionDynamicMfg::DynamicEnabled())
        reading.asked = reading.applied;
    reading.failed = status.backendError || status.notPresented;
    if (!generating)
    {
        reading = {};
        if (elapsed > 500.0 && elapsed < 2000.0 && counted > 0)
            reading.realFps = reading.finalFps = (double) counted * 1000.0 / elapsed;
    }

    // Its two seconds have passed (or the menu, which measures all the time, is open)
    if ((menuOpen || second == 2) && state.swapchainApi == DX12)
        if (const auto latency = IlionLatency::Get(LatencyReducerId()); latency.valid && latency.system >= 0.0)
            reading.latencyMs = latency.system;
    second = (second + 1) % 15;

    if (second % 2 == 1 || share < 0.0)
        if (!GameVideoMemory(usedGb, share))
            usedGb = share = -1.0;
    reading.vramUsedGb = usedGb;
    reading.vramShare = share;

    const std::string conditions = StrFmt("%d %s %d %d %s %.0f", generating ? 1 : 0, status.name, status.requested, (int) config->ForceVsync.value_or(false), CompareConditions(state).c_str(),
                                          config->FramerateLimit.value_or_default());
    gDoctor.Second(now, reading, menuOpen, conditions);
}
