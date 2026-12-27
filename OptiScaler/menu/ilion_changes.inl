// ILION: the settings changed from the menu, one line each with what it had before and the way back. The settings are
// looked at ten times a second while the menu is open and only then; a change made outside the menu is not one of these.
// Included by menu_common.cpp before the interface.

#pragma execution_character_set(push, "utf-8")

namespace IlionChanges
{
struct Watched
{
    std::string name;
    std::string text; // the value in words; two equal texts are the same value
    std::function<void()> restore;
};
struct Change
{
    size_t which = 0;
    std::string name, from, to;
    std::function<void()> undo;
    bool saved = false;
};
static std::vector<Watched> last;
static std::vector<Change> changes; // the latest first
static double nextLook = 0.0;
static int lastFrame = -10;

static const char* OnOff(bool on) { return on ? ShellText("On", "Activado", "Ligado", "Вкл.") : ShellText("Off", "Apagado", "Desligado", "Выкл."); }

// The settings with a way back that is complete: what restores one is what the menu does to change it
static std::vector<Watched> Now(float& limitFps, float& mipBias, Upscaler& running)
{
    auto config = Config::Instance();
    auto& state = State::Instance();
    const char* game = ShellText("Game", "Juego", "Jogo", "Игра");
    std::vector<Watched> all;

    {
        std::string name;
        int best = 0;
        const auto catalog = GatherUpscalers(state.currentFeature);
        for (const auto& v : catalog.variants)
        {
            const int value = v.status.selected ? 2 : v.status.active ? 1 : 0;
            if (value > best)
                best = value, name = v.name;
        }
        all.push_back({ ShellText("Upscaler", "Escalador", "Upscaler", "Апскейлер"), name.empty() ? "-" : name,
                        [name]()
                        {
                            const auto now = GatherUpscalers(State::Instance().currentFeature);
                            for (const auto& v : now.variants)
                                if (v.name == name && v.usable)
                                {
                                    ChooseUpscalerVariant(v);
                                    return;
                                }
                        } });
    }
    {
        const std::optional<FSR4Model> model = config->Fsr4Model;
        all.push_back({ ShellText("FSR 4 model", "Modelo FSR 4", "Modelo FSR 4", "Модель FSR 4"), model.has_value() ? FSR4Models::Name(model.value()) : Tr("Automatic"),
                        [model, &running]()
                        {
                            auto& state = State::Instance();
                            const auto feature = state.currentFeature;
                            Config::Instance()->Fsr4Model = model;
                            if (!IsUpscalerActive(feature))
                                return;
                            state.newBackend = running;
                            MARK_ALL_BACKENDS_CHANGED();
                        } });
    }
    {
        const std::optional<int> xefg = config->FGXeFGInterpolationCount, own = config->FGDLSSGInterpolationCount, game_ = config->FGDLSSGOverrideInterpolationCount;
        const std::optional<bool> enabled = config->FGEnabled;
        const auto provider = IlionDynamicMfg::Current();
        const bool external = provider == IlionDynamicMfg::Provider::DlssgGame && state.activeFgOutput == FGOutput::NoFG;
        const std::string text = external ? (!game_.has_value() ? std::string(game) : game_.value() == 0 ? std::string(OnOff(false)) : StrFmt("%dX", game_.value() + 1))
                                 : provider == IlionDynamicMfg::Provider::None ? std::string(OnOff(config->IsFGEnabled()))
                                 : config->IsFGEnabled()                       ? StrFmt("%dX", IlionDynamicMfg::MaxCount() + 1)
                                                                               : std::string(OnOff(false));
        all.push_back({ "Frame Gen", text,
                        [=]()
                        {
                            auto config = Config::Instance();
                            const bool was = config->IsFGEnabled();
                            config->FGXeFGInterpolationCount = xefg;
                            config->FGDLSSGInterpolationCount = own;
                            config->FGEnabled = enabled;
                            if (config->IsFGEnabled() && !was)
                                State::Instance().fgChanged = true;
                            if (config->FGDLSSGOverrideInterpolationCount != game_)
                            {
                                config->FGDLSSGOverrideInterpolationCount = game_;
                                StreamlineHooks::requestDlssgOptionsUpdate("undone in the menu");
                            }
                        } });
    }
    {
        const std::optional<float> limit = config->FramerateLimit;
        all.push_back({ ShellText("FPS limit", "Límite de FPS", "Limite de FPS", "Лимит FPS"),
                        limit.value_or(0.0f) < 0.5f ? std::string(ShellText("None", "Sin límite", "Sem limite", "Нет")) : StrFmt("%.0f", limit.value()),
                        [limit, &limitFps]()
                        {
                            Config::Instance()->FramerateLimit = limit;
                            limitFps = limit.value_or(0.0f);
                        } });
    }
    {
        const std::optional<bool> vsync = config->ForceVsync;
        all.push_back({ "V-Sync", vsync.has_value() ? OnOff(vsync.value()) : game,
                        [vsync]()
                        {
                            auto& state = State::Instance();
                            Config::Instance()->ForceVsync = vsync;
                            if (state.activeFgOutput == FGOutput::XeFG && state.CurrentFG() != nullptr)
                                state.WAR_xefgRequestFGToggle = true;
                        } });
    }
    {
        const auto mode = IlionLatency::Current();
        const LowLatencyInput input = config->LowLatencyInput.value_or_default();
        const LowLatencyMode output = config->LowLatencyOutput.value_or_default();
        const ForceReflex force = config->FN_ForceReflex.value_or_default();
        const char* words[] = { Tr("Automatic"), Tr("Manual"), Tr("Off") };
        std::string text = words[std::clamp((int) mode, 0, 2)];
        if (mode == IlionLatency::Manual)
            text = output == LowLatencyMode::Auto ? std::string("Auto") : IlionLatency::TechText(output);
        // Two different choices never read the same
        if (mode == IlionLatency::Manual && input != LowLatencyInput::Auto)
            text += " (" + std::string(magic_enum::enum_name(input)) + ")";
        if (mode == IlionLatency::Manual && force != ForceReflex::InGame)
            text += force == ForceReflex::ForceEnable ? " +" : " -";
        all.push_back({ ShellText("Low latency", "Baja latencia", "Baixa latência", "Низкая задержка"), text,
                        [=]()
                        {
                            IlionLatency::Apply(mode);
                            if (mode != IlionLatency::Manual)
                                return;
                            auto config = Config::Instance();
                            config->LowLatencyInput = input;
                            config->LowLatencyOutput = output;
                            config->FN_ForceReflex = force;
                        } });
    }
    {
        const std::optional<bool> all_ = config->UpscaleRatioOverrideEnabled, modes = config->QualityRatioOverrideEnabled;
        const std::optional<float> value = config->UpscaleRatioOverrideValue;
        all.push_back({ ShellText("Game's resolution", "Resolución", "Resolução", "Разрешение"),
                        config->UpscaleRatioOverrideEnabled.value_or_default() ? StrFmt("%.2fx", config->UpscaleRatioOverrideValue.value_or_default())
                        : config->QualityRatioOverrideEnabled.value_or_default() ? std::string(ShellText("By mode", "Por modo", "Por modo", "По режиму"))
                                                                                 : std::string(game),
                        [=]()
                        {
                            auto config = Config::Instance();
                            config->UpscaleRatioOverrideEnabled = all_;
                            config->UpscaleRatioOverrideValue = value;
                            config->QualityRatioOverrideEnabled = modes;
                        } });
    }
    {
        const std::optional<bool> own = config->OverrideSharpness;
        const std::optional<float> value = config->Sharpness;
        all.push_back({ ShellText("Sharpness", "Nitidez", "Nitidez", "Резкость"),
                        config->OverrideSharpness.value_or_default() ? StrFmt("%.2f", config->Sharpness.value_or_default()) : std::string(game),
                        [=]()
                        {
                            Config::Instance()->OverrideSharpness = own;
                            Config::Instance()->Sharpness = value;
                        } });
    }
    {
        const std::optional<float> bias = config->MipmapBiasOverride;
        all.push_back({ ShellText("Texture detail", "Texturas", "Texturas", "Текстуры"), bias.has_value() ? StrFmt("%+.2f", bias.value()) : std::string(game),
                        [bias, &mipBias]()
                        {
                            Config::Instance()->MipmapBiasOverride = bias;
                            mipBias = bias.value_or(0.0f);
                        } });
    }
    const auto onOff = [&](const char* name, CustomOptional<bool>& setting)
    {
        const std::optional<bool> was = setting;
        all.push_back({ name, OnOff(setting.value_or_default()), [was, &setting]() { setting = was; } });
    };
    onOff("Overlay", config->ShowFps);
    onOff(ShellText("Colour", "Mejoras de color", "Cores", "Цвет"), config->GfxEnabled);
    onOff("Neural Rendering", config->DlssNrEnabled);
    return all;
}

static void Look(float& limitFps, float& mipBias, Upscaler& running, bool at = false)
{
    const double now = ImGui::GetTime();
    const int frame = ImGui::GetFrameCount();
    const bool opened = frame - lastFrame > 2;
    lastFrame = frame;
    if (!opened && !at && now < nextLook)
        return;
    nextLook = now + 0.1;
    auto seen = Now(limitFps, mipBias, running);
    if (!opened && last.size() == seen.size())
        for (size_t i = 0; i < seen.size(); i++)
        {
            if (seen[i].text == last[i].text)
                continue;
            const auto known = std::find_if(changes.begin(), changes.end(), [i](const Change& c) { return c.which == i; });
            Change change = known != changes.end() ? *known : Change { i, seen[i].name, last[i].text, {}, last[i].restore };
            if (known != changes.end())
                changes.erase(known);
            change.to = seen[i].text;
            change.saved = false;
            if (change.from != change.to) // back where it was: no change
                changes.insert(changes.begin(), std::move(change));
        }
    last = std::move(seen);
}

static void Saved()
{
    for (auto& change : changes)
        change.saved = true;
}
} // namespace IlionChanges

#pragma execution_character_set(pop)
