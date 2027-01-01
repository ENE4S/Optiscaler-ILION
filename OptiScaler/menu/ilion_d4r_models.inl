// ILION 1.5.9: DLSS on Radeon through the D4R plugin (d4r 0.2). It runs NVIDIA's three models that upscale natively. The
// menu names them by their DLSS generation, which is what people know; the letter is the model. Its Ray Reconstruction
// isn't used: OpenRR does it (CustomProviders::Register). Included by menu_common.cpp before UpscalerLabel.

using CustomProviderManifest::IsD4r;

struct D4rModel
{
    uint32_t preset; // NGX's number of the model
    const char* name;
    const char* shortName;
};

static const D4rModel kD4rModels[] = {
    { NVSDK_NGX_DLSS_Hint_Render_Preset_K, "DLSS 4 \xC2\xB7 K (D4R)", "DLSS 4 \xC2\xB7 K" },
    { NVSDK_NGX_DLSS_Hint_Render_Preset_M, "DLSS 4.5 \xC2\xB7 M (D4R)", "DLSS 4.5 \xC2\xB7 M" },
    { NVSDK_NGX_DLSS_Hint_Render_Preset_L, "DLSS 4.5 \xC2\xB7 L (D4R)", "DLSS 4.5 \xC2\xB7 L" },
};

// D4R is for Radeon: on any other GPU it isn't offered (NVIDIA runs the real DLSS)
static bool D4rGpu() { return IdentifyGpu::getPrimaryGpu().vendorId == VendorId::AMD; }

// M and L need RDNA 3 or newer; D4R answers K for them on anything older
static bool D4rRunsNewModels()
{
    const auto generation = IdentifyGpu::getPrimaryGpu().amdHwGeneration;
    return generation == device_info::HwGeneration::kGfx11 || generation == device_info::HwGeneration::kGfx11_5 ||
           generation == device_info::HwGeneration::kGfx12;
}

// What D4R runs for a preset asked: M or L, and K for everything else
static uint32_t D4rPreset(uint32_t asked)
{
    const bool newer = asked == NVSDK_NGX_DLSS_Hint_Render_Preset_M || asked == NVSDK_NGX_DLSS_Hint_Render_Preset_L;
    return newer && D4rRunsNewModels() ? asked : (uint32_t) NVSDK_NGX_DLSS_Hint_Render_Preset_K;
}

static uint32_t D4rPresetChosen()
{
    const auto config = Config::Instance();
    return D4rPreset(config->RenderPresetOverride.value_or_default() ? config->RenderPresetForAll.value_or_default() : 0);
}

// The model of the D4R upscaler that runs now: what was asked when it was created
static uint32_t D4rPresetRunning() { return D4rPreset(State::Instance().dlssPresetAsked.load()); }

static const char* D4rModelName(uint32_t preset)
{
    for (const auto& model : kD4rModels)
        if (model.preset == preset)
            return model.name;
    return kD4rModels[0].name;
}

// For what, beside its name in the open lists
static std::string D4rModelUse(uint32_t preset)
{
    if (preset == 0)
        return {};
    return std::string("  -  ") +
           (preset == NVSDK_NGX_DLSS_Hint_Render_Preset_K
                ? ShellText("Quality and Balanced", "Calidad y Equilibrado", "Qualidade e Equilibrado", "Качество и Баланс")
            : preset == NVSDK_NGX_DLSS_Hint_Render_Preset_M
                ? ShellText("Performance", "Rendimiento", "Desempenho", "Производительность")
                : ShellText("Ultra Performance", "Ultra rendimiento", "Ultra desempenho", "Ультрапроизводительность"));
}

static std::string D4rModelTip(uint32_t preset)
{
    std::string tip;
    if (preset == NVSDK_NGX_DLSS_Hint_Render_Preset_K)
        tip = ShellText("DLSS 4, model K. The fastest of the three. Best for the game's Quality, Balanced and DLAA modes.",
                        "DLSS 4, modelo K. El más rápido de los tres. El mejor para los modos Calidad, Equilibrado y DLAA del juego.",
                        "DLSS 4, modelo K. O mais rápido dos três. O melhor para os modos Qualidade, Equilibrado e DLAA do jogo.",
                        "DLSS 4, модель K. Самая быстрая из трёх. Лучше всего для режимов «Качество», «Баланс» и DLAA.");
    else if (preset == NVSDK_NGX_DLSS_Hint_Render_Preset_M)
        tip = ShellText("DLSS 4.5, model M. Made for the game's Performance mode. It costs more GPU time than DLSS 4.",
                        "DLSS 4.5, modelo M. Hecho para el modo Rendimiento del juego. Cuesta más GPU que DLSS 4.",
                        "DLSS 4.5, modelo M. Feito para o modo Desempenho do jogo. Custa mais GPU que o DLSS 4.",
                        "DLSS 4.5, модель M. Для режима «Производительность». Нагружает GPU сильнее, чем DLSS 4.");
    else
        tip = ShellText("DLSS 4.5, model L. Made for the game's Ultra Performance mode, above all at 4K. The slowest of the three.",
                        "DLSS 4.5, modelo L. Hecho para el modo Ultra rendimiento del juego, sobre todo en 4K. El más lento de los tres.",
                        "DLSS 4.5, modelo L. Feito para o modo Ultra desempenho do jogo, sobretudo em 4K. O mais lento dos três.",
                        "DLSS 4.5, модель L. Для режима «Ультрапроизводительность», прежде всего в 4K. Самая медленная из трёх.");
    tip += "\n";
    tip += ShellText("NVIDIA's own model running on your Radeon through D4R. Switches while the game runs.",
                     "El modelo de NVIDIA funcionando en tu Radeon a través de D4R. Cambia sin reiniciar el juego.",
                     "O modelo da NVIDIA funcionando na sua Radeon através do D4R. Troca com o jogo em execução.",
                     "Модель NVIDIA на вашей Radeon через D4R. Переключается во время игры.");
    return tip;
}

// The upscaler that runs is D4R's
static bool D4rFeature(IFeature* feature) { return feature != nullptr && IsD4r(feature->CustomName()); }

// The game's Ray Reconstruction (OpenRR) is what upscales now: the chosen upscaler waits
static bool RayUpscales()
{
    const auto openRr = IlionOpenRr::Get();
    return openRr.install.loaded && IlionOpenRr::RrRunning(openRr.telemetry) && openRr.telemetry.renderW > 0;
}
// The sign: with Ray Reconstruction on no upscaler can work, and only the game turns it off
static const char* RaySignText()
{
    return ShellText("To change the upscaler, turn off Ray Reconstruction in the game", "Para cambiar de escalador, apaga Ray Reconstruction en el juego",
                     "Para mudar o upscaler, desligue o Ray Reconstruction no jogo", "Чтобы сменить апскейлер, выключите Ray Reconstruction в игре");
}
// Inside an open list of upscalers, before them
static void RaySignInList()
{
    if (!RayUpscales())
        return;
    std::string text = RaySignText(); // in two lines: the list is as narrow as its combo
    if (const auto comma = text.find(", "); comma != std::string::npos)
        text[comma + 1] = '\n';
    ImGui::TextColored(IlionTheme::ShellPal::Yellow, "%s", text.c_str());
    ImGui::Separator();
}
static const char* RayUpscalesText()
{
    return ShellText("Now: Ray Reconstruction", "Ahora: Ray Reconstruction",
                     "Agora: Ray Reconstruction", "Сейчас: Ray Reconstruction");
}
